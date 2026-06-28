#pragma once
#include <thread>
#include <atomic>
#include <mutex>
#include <string>
#include <array>
#include "AudioSource/SynthAudioSource.hpp"
#include "Hardware/LcdI2C.hpp"

class OscController;

enum class SynthParam { ATK, DEC, SUS, REL, VOL };

// ── botão dedicado de waveform ────────────────────────────────────────────────
static constexpr int GPIO_WAVE_BTN = 21;   // pino físico 40

// ── GPIO de cada encoder KY-040 ──────────────────────────────────────────────
//  ENC0 → Attack    (pinos 11, 12)
//  ENC1 → Decay     (pinos 15, 16)
//  ENC2 → Sustain   (pinos 22, 29)
//  ENC3 → Release   (pinos 32, 33)
//  ENC4 → Volume    (pinos 36, 37)

struct EncoderPins { int clk; int dt; };

static constexpr int NUM_ENCODERS = 5;

static constexpr EncoderPins ENC_PINS[NUM_ENCODERS] = {
    { 27, 24 },   // ENC0 — Attack TESTE (pinos 13 e 18)
    { 22, 23 },   // ENC1 — Decay
    { 25,  5 },   // ENC2 — Sustain
    { 12, 13 },   // ENC3 — Release
    { 16, 26 },   // ENC4 — Volume
};

static constexpr SynthParam ENC_PARAM[NUM_ENCODERS] = {
    SynthParam::ATK,
    SynthParam::DEC,
    SynthParam::SUS,
    SynthParam::REL,
    SynthParam::VOL,
};

class HardwareController {
public:
    HardwareController(SynthAudioSource* synth);
    ~HardwareController();
    void start();
    void stop();

    void setOscController(OscController* osc) { oscController = osc; }

    // Atualizações remotas (front/preset) — sem reenviar OSC
    void remoteSetWaveform(WaveformType w);
    void remoteSetAttack(float seconds);
    void remoteSetDecay(float seconds);
    void remoteSetSustain(float value);
    void remoteSetRelease(float seconds);
    void remoteSetVolume(float value01);

private:
    SynthAudioSource* synth;
    OscController*    oscController = nullptr;
    LcdI2C            lcd;
    std::thread       pollThread;
    std::atomic<bool> running{false};
    std::mutex        stateMutex;

    // estado do synth
    WaveformType wave    = WaveformType::Sine;
    float attack         = 0.10f;
    float decay          = 0.20f;
    float sustain        = 0.70f;
    float release        = 0.50f;
    float volume         = 0.15f;

    // último parâmetro alterado — exibido na linha 2 do LCD
    SynthParam lastParam = SynthParam::ATK;

    // estado dos encoders
    struct EncState { int lastClk = 1; };
    std::array<EncState, NUM_ENCODERS> encState;

    // debounce do botão de waveform
    int  waveBtnCount = 0;
    bool waveBtnFired = false;

    // display
    std::string lastLine1;
    std::string lastLine2;

    void pollLoop();
    void onEncoderTurn(int idx, int direction);
    void onWavePress();

    void applyToSynth();
    void updateDisplay();
    void sendStateToBackend();

    float& paramRef(SynthParam p);
    float  paramStep(SynthParam p);
    float  paramMin(SynthParam p);
    float  paramMax(SynthParam p);
    std::string paramName(SynthParam p);
    std::string formatValue(SynthParam p);
    WaveformType cycleWaveform(WaveformType w);
    std::string  waveformName(WaveformType w);
    std::string  waveformOscName(WaveformType w);
};
