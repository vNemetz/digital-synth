#include "Hardware/HardwareController.hpp"
#include "Control/OscController.hpp"

#include <chrono>
#include <thread>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <iostream>

#ifdef HARDWARE_ENABLED
#include <pigpio.h>
#endif

static constexpr int WAVE_BTN_DEBOUNCE = 3;  // leituras LOW consecutivas (~6ms)

HardwareController::HardwareController(SynthAudioSource* synth)
    : synth(synth), lcd(1, 0x27)
{
#ifdef HARDWARE_ENABLED
    if (gpioInitialise() < 0)
        throw std::runtime_error("pigpio: falha ao inicializar");

    // botão waveform
    gpioSetMode(GPIO_WAVE_BTN, PI_INPUT);
    gpioSetPullUpDown(GPIO_WAVE_BTN, PI_PUD_UP);

    // encoders — só CLK e DT, sem SW
    for (int i = 0; i < NUM_ENCODERS; ++i) {
        gpioSetMode(ENC_PINS[i].clk, PI_INPUT);
        gpioSetMode(ENC_PINS[i].dt,  PI_INPUT);
        gpioSetPullUpDown(ENC_PINS[i].clk, PI_PUD_UP);
        gpioSetPullUpDown(ENC_PINS[i].dt,  PI_PUD_UP);
        encState[i].lastClk = 1;
    }

    lcd.init();
    updateDisplay();
#endif
}

HardwareController::~HardwareController() {
    stop();
#ifdef HARDWARE_ENABLED
    gpioTerminate();
#endif
}

void HardwareController::start() {
    running = true;
    pollThread = std::thread(&HardwareController::pollLoop, this);
}

void HardwareController::stop() {
    running = false;
    if (pollThread.joinable()) pollThread.join();
}

// ── poll loop ─────────────────────────────────────────────────────────────────

void HardwareController::pollLoop() {
    using namespace std::chrono_literals;

    while (running) {
#ifdef HARDWARE_ENABLED
        // ── botão waveform ────────────────────────────────────────────────────
        int waveSw = gpioRead(GPIO_WAVE_BTN);
        if (waveSw == 0) {
            waveBtnCount++;
            if (waveBtnCount == WAVE_BTN_DEBOUNCE && !waveBtnFired) {
                waveBtnFired = true;
                std::lock_guard<std::mutex> lock(stateMutex);
                onWavePress();
            }
        } else {
            waveBtnCount = 0;
            waveBtnFired = false;
        }

        // ── encoders ──────────────────────────────────────────────────────────
        for (int i = 0; i < NUM_ENCODERS; ++i) {
            int clk = gpioRead(ENC_PINS[i].clk);
            int dt  = gpioRead(ENC_PINS[i].dt);

            if (encState[i].lastClk == 1 && clk == 0) {
                std::lock_guard<std::mutex> lock(stateMutex);
                onEncoderTurn(i, dt == 0 ? -1 : +1);
            }
            encState[i].lastClk = clk;
        }
#endif
        std::this_thread::sleep_for(2ms);
    }
}

// ── handlers (chamados com stateMutex adquirido) ──────────────────────────────

void HardwareController::onWavePress() {
    wave = cycleWaveform(wave);
    std::cout << "BTN WAVE → " << waveformName(wave) << std::endl;
    applyToSynth();
    updateDisplay();
    sendStateToBackend();
}

void HardwareController::onEncoderTurn(int idx, int direction) {
    SynthParam p = ENC_PARAM[idx];
    float& v = paramRef(p);
    v = std::clamp(v + direction * paramStep(p), paramMin(p), paramMax(p));
    lastParam = p;

    std::cout << "ENC" << idx << (direction > 0 ? " +" : " -")
              << " " << paramName(p) << ": " << formatValue(p) << std::endl;

    applyToSynth();
    updateDisplay();
    sendStateToBackend();
}

// ── atualizações remotas (front → LCD) ───────────────────────────────────────

void HardwareController::remoteSetWaveform(WaveformType w) {
    std::lock_guard<std::mutex> lock(stateMutex);
    if (wave == w) return;
    wave = w;
    std::cout << "OSC ← waveform: " << waveformName(wave) << std::endl;
    applyToSynth();
    updateDisplay();
}

void HardwareController::remoteSetAttack(float seconds) {
    std::lock_guard<std::mutex> lock(stateMutex);
    attack = std::clamp(seconds, paramMin(SynthParam::ATK), paramMax(SynthParam::ATK));
    lastParam = SynthParam::ATK;
    applyToSynth();
    updateDisplay();
}

void HardwareController::remoteSetDecay(float seconds) {
    std::lock_guard<std::mutex> lock(stateMutex);
    decay = std::clamp(seconds, paramMin(SynthParam::DEC), paramMax(SynthParam::DEC));
    lastParam = SynthParam::DEC;
    applyToSynth();
    updateDisplay();
}

void HardwareController::remoteSetSustain(float value) {
    std::lock_guard<std::mutex> lock(stateMutex);
    sustain = std::clamp(value, paramMin(SynthParam::SUS), paramMax(SynthParam::SUS));
    lastParam = SynthParam::SUS;
    applyToSynth();
    updateDisplay();
}

void HardwareController::remoteSetRelease(float seconds) {
    std::lock_guard<std::mutex> lock(stateMutex);
    release = std::clamp(seconds, paramMin(SynthParam::REL), paramMax(SynthParam::REL));
    lastParam = SynthParam::REL;
    applyToSynth();
    updateDisplay();
}

void HardwareController::remoteSetVolume(float value01) {
    std::lock_guard<std::mutex> lock(stateMutex);
    volume = std::clamp(value01, paramMin(SynthParam::VOL), paramMax(SynthParam::VOL));
    lastParam = SynthParam::VOL;
    applyToSynth();
    updateDisplay();
}

// ── synth + display ───────────────────────────────────────────────────────────

void HardwareController::applyToSynth() {
    synth->setOscillatorsWaveforms(wave, wave);
    synth->setAmplitudeEnvParams(attack, decay, sustain, release);
    synth->setMasterVolume(volume);
}

void HardwareController::updateDisplay() {
    // Linha 1: waveform por extenso
    std::string line1 = "Wave: " + waveformName(wave);
    line1.resize(16, ' ');

    // Linha 2: último parâmetro alterado + valor atual
    std::string line2 = paramName(lastParam) + ": " + formatValue(lastParam);
    line2.resize(16, ' ');

    if (line1 != lastLine1) {
        lcd.setCursor(0, 0);
        lcd.print(line1);
        lastLine1 = line1;
    }
    if (line2 != lastLine2) {
        lcd.setCursor(0, 1);
        lcd.print(line2);
        lastLine2 = line2;
    }
}

void HardwareController::sendStateToBackend() {
    if (oscController == nullptr) return;

    std::ostringstream json;
    json << std::fixed << std::setprecision(4);
    json << "{"
         << "\"waveform\":\"" << waveformOscName(wave) << "\","
         << "\"volume\":"     << static_cast<int>(volume * 100.0f) << ","
         << "\"adsr\":{"
         <<   "\"attack\":"   << (attack  * 1000.0f) << ","
         <<   "\"decay\":"    << (decay   * 1000.0f) << ","
         <<   "\"sustain\":"  << sustain              << ","
         <<   "\"release\":"  << (release * 1000.0f)
         << "}"
         << "}";

    oscController->sendStateJson(juce::String(json.str()));
    std::cout << "OSC → /synth/state " << json.str() << std::endl;
}

// ── helpers de parâmetro ──────────────────────────────────────────────────────

float& HardwareController::paramRef(SynthParam p) {
    switch (p) {
        case SynthParam::ATK: return attack;
        case SynthParam::DEC: return decay;
        case SynthParam::SUS: return sustain;
        case SynthParam::REL: return release;
        case SynthParam::VOL: return volume;
        default:              return volume;
    }
}

float HardwareController::paramStep(SynthParam p) {
    switch (p) {
        case SynthParam::SUS:
        case SynthParam::VOL: return 0.05f;
        default:              return 0.05f;
    }
}

float HardwareController::paramMin(SynthParam p) {
    (void)p;
    return 0.00f;
}

float HardwareController::paramMax(SynthParam p) {
    switch (p) {
        case SynthParam::ATK:
        case SynthParam::DEC:
        case SynthParam::REL: return 3.00f;
        default:              return 1.00f;
    }
}

std::string HardwareController::paramName(SynthParam p) {
    switch (p) {
        case SynthParam::ATK: return "Attack";
        case SynthParam::DEC: return "Decay";
        case SynthParam::SUS: return "Sustain";
        case SynthParam::REL: return "Release";
        case SynthParam::VOL: return "Volume";
        default:              return "???";
    }
}

std::string HardwareController::formatValue(SynthParam p) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(2);
    switch (p) {
        case SynthParam::ATK: ss << attack  << "s"; break;
        case SynthParam::DEC: ss << decay   << "s"; break;
        case SynthParam::REL: ss << release << "s"; break;
        case SynthParam::SUS: ss << sustain;         break;
        case SynthParam::VOL: ss << static_cast<int>(volume * 100) << "%"; break;
        default: break;
    }
    return ss.str();
}

WaveformType HardwareController::cycleWaveform(WaveformType w) {
    switch (w) {
        case WaveformType::Sine:     return WaveformType::Square;
        case WaveformType::Square:   return WaveformType::Sawtooth;
        case WaveformType::Sawtooth: return WaveformType::Triangle;
        case WaveformType::Triangle: return WaveformType::Sine;
        default:                     return WaveformType::Sine;
    }
}

std::string HardwareController::waveformName(WaveformType w) {
    switch (w) {
        case WaveformType::Sine:     return "SINE";
        case WaveformType::Square:   return "SQUARE";
        case WaveformType::Sawtooth: return "SAWTOOTH";
        case WaveformType::Triangle: return "TRIANGLE";
        default:                     return "????";
    }
}

std::string HardwareController::waveformOscName(WaveformType w) {
    switch (w) {
        case WaveformType::Sine:     return "sine";
        case WaveformType::Square:   return "square";
        case WaveformType::Sawtooth: return "sawtooth";
        case WaveformType::Triangle: return "triangle";
        default:                     return "sine";
    }
}
