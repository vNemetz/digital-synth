#include "Hardware/HardwareController.hpp"

#include <chrono>
#include <thread>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <stdexcept>

#ifdef HARDWARE_ENABLED
#include <pigpio.h>
#endif

static const std::array<int, 5> GPIO_PINS = {
    GPIO_OSC1, GPIO_OSC2, GPIO_SELECT, GPIO_UP, GPIO_DOWN
};

HardwareController::HardwareController(SynthAudioSource* synth)
    : synth(synth), lcd(1, 0x27)
{
#ifdef HARDWARE_ENABLED
    if (gpioInitialise() < 0)
        throw std::runtime_error("Failed to initialise pigpio");

    for (int pin : GPIO_PINS) {
        gpioSetMode(pin, PI_INPUT);
        gpioSetPullUpDown(pin, PI_PUD_UP);
    }
#endif
    lcd.init();
    updateDisplay();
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

void HardwareController::pollLoop() {
    using namespace std::chrono_literals;

    // index mapping: 0=OSC1, 1=OSC2, 2=SELECT, 3=UP, 4=DOWN
    while (running) {
        std::array<int, 5> current;
        for (int i = 0; i < 5; ++i) {
#ifdef HARDWARE_ENABLED
            current[i] = gpioRead(GPIO_PINS[i]);
#else
            current[i] = 1; // pull-up: not pressed
#endif
        }

        // detect falling edge (HIGH→LOW = button pressed)
        if (lastState[0] == 1 && current[0] == 0) onOsc1Press();
        if (lastState[1] == 1 && current[1] == 0) onOsc2Press();
        if (lastState[2] == 1 && current[2] == 0) onSelectPress();
        if (lastState[3] == 1 && current[3] == 0) onValueUp();
        if (lastState[4] == 1 && current[4] == 0) onValueDown();

        lastState = current;
        std::this_thread::sleep_for(20ms);
    }
}

// ── button handlers ──────────────────────────────────────────────────────────

void HardwareController::onOsc1Press() {
    osc1Wave = cycleWaveform(osc1Wave);
    applyToSynth();
    updateDisplay();
}

void HardwareController::onOsc2Press() {
    osc2Wave = cycleWaveform(osc2Wave);
    applyToSynth();
    updateDisplay();
}

void HardwareController::onSelectPress() {
    int next = (static_cast<int>(selectedParam) + 1) % static_cast<int>(SynthParam::COUNT);
    selectedParam = static_cast<SynthParam>(next);
    updateDisplay();
}

void HardwareController::onValueUp() {
    float& val = paramRef(selectedParam);
    val = std::clamp(val + paramStep(selectedParam), paramMin(selectedParam), paramMax(selectedParam));
    applyToSynth();
    updateDisplay();
}

void HardwareController::onValueDown() {
    float& val = paramRef(selectedParam);
    val = std::clamp(val - paramStep(selectedParam), paramMin(selectedParam), paramMax(selectedParam));
    applyToSynth();
    updateDisplay();
}

// ── synth + display ──────────────────────────────────────────────────────────

void HardwareController::applyToSynth() {
    synth->setOscillatorsWaveforms(osc1Wave, osc2Wave);
    synth->setAmplitudeEnvParams(attack, decay, sustain, release);
    synth->setMasterVolume(volume);
    synth->setOscMix(oscMix);
}

void HardwareController::updateDisplay() {
    // linha 1: "W1:SAW  W2:SQR  " (16 chars)
    std::string line1 = "W1:" + waveformName(osc1Wave) + "  W2:" + waveformName(osc2Wave) + "   ";
    line1 = line1.substr(0, 16);

    // linha 2: ">ATK:  0.30s    " (16 chars)
    std::string line2 = ">" + paramName(selectedParam) + ": " + formatValue(selectedParam);
    line2.resize(16, ' ');

    lcd.setCursor(0, 0);
    lcd.print(line1);
    lcd.setCursor(0, 1);
    lcd.print(line2);
}

// ── helpers ──────────────────────────────────────────────────────────────────

WaveformType HardwareController::cycleWaveform(WaveformType current) {
    switch (current) {
        case WaveformType::Sine:     return WaveformType::Square;
        case WaveformType::Square:   return WaveformType::Sawtooth;
        case WaveformType::Sawtooth: return WaveformType::Triangle;
        case WaveformType::Triangle: return WaveformType::Sine;
        default:                     return WaveformType::Sine;
    }
}

std::string HardwareController::waveformName(WaveformType w) {
    switch (w) {
        case WaveformType::Sine:     return "SIN";
        case WaveformType::Square:   return "SQR";
        case WaveformType::Sawtooth: return "SAW";
        case WaveformType::Triangle: return "TRI";
        default:                     return "???";
    }
}

std::string HardwareController::paramName(SynthParam p) {
    switch (p) {
        case SynthParam::ATK: return "ATK";
        case SynthParam::DEC: return "DEC";
        case SynthParam::SUS: return "SUS";
        case SynthParam::REL: return "REL";
        case SynthParam::MIX: return "MIX";
        case SynthParam::VOL: return "VOL";
        default:              return "???";
    }
}

std::string HardwareController::formatValue(SynthParam p) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(2);
    switch (p) {
        case SynthParam::ATK: ss << attack  << "s"; break;
        case SynthParam::DEC: ss << decay   << "s"; break;
        case SynthParam::SUS: ss << sustain;         break;
        case SynthParam::REL: ss << release << "s"; break;
        case SynthParam::MIX: ss << oscMix;          break;
        case SynthParam::VOL: ss << volume;           break;
        default: break;
    }
    return ss.str();
}

float HardwareController::paramStep(SynthParam p) {
    switch (p) {
        case SynthParam::SUS:
        case SynthParam::MIX:
        case SynthParam::VOL: return 0.05f;
        default:              return 0.05f;
    }
}

float& HardwareController::paramRef(SynthParam p) {
    switch (p) {
        case SynthParam::ATK: return attack;
        case SynthParam::DEC: return decay;
        case SynthParam::SUS: return sustain;
        case SynthParam::REL: return release;
        case SynthParam::MIX: return oscMix;
        case SynthParam::VOL: return volume;
        default:              return volume;
    }
}

float HardwareController::paramMin(SynthParam p) {
    switch (p) {
        case SynthParam::ATK:
        case SynthParam::DEC:
        case SynthParam::REL: return 0.01f;
        default:              return 0.00f;
    }
}

float HardwareController::paramMax(SynthParam p) {
    switch (p) {
        case SynthParam::ATK:
        case SynthParam::DEC:
        case SynthParam::REL: return 3.00f;
        case SynthParam::SUS:
        case SynthParam::MIX:
        case SynthParam::VOL: return 1.00f;
        default:              return 1.00f;
    }
}
