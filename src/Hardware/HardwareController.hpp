#pragma once
#include <thread>
#include <atomic>
#include <string>
#include <array>
#include "AudioSource/SynthAudioSource.hpp"
#include "Hardware/LcdI2C.hpp"

enum class SynthParam { ATK, DEC, SUS, REL, MIX, VOL, COUNT };

static constexpr int GPIO_OSC1   = 17;
static constexpr int GPIO_OSC2   = 27;
static constexpr int GPIO_SELECT = 22;
static constexpr int GPIO_UP     = 23;
static constexpr int GPIO_DOWN   = 24;

class HardwareController {
public:
    HardwareController(SynthAudioSource* synth);
    ~HardwareController();
    void start();
    void stop();

private:
    SynthAudioSource*  synth;
    LcdI2C             lcd;
    std::thread        pollThread;
    std::atomic<bool>  running{false};

    int gpioHandle = -1;

    // UI state
    SynthParam   selectedParam = SynthParam::ATK;
    WaveformType osc1Wave      = WaveformType::Sine;
    WaveformType osc2Wave      = WaveformType::Sine;

    // synth parameter values
    float attack  = 0.10f;
    float decay   = 0.20f;
    float sustain = 0.70f;
    float release = 0.50f;
    float oscMix  = 0.50f;
    float volume  = 0.15f;

    // debounce: last known state per GPIO
    std::array<int, 5> lastState{1, 1, 1, 1, 1};

    void pollLoop();
    void onOsc1Press();
    void onOsc2Press();
    void onSelectPress();
    void onValueUp();
    void onValueDown();
    void applyToSynth();
    void updateDisplay();

    WaveformType cycleWaveform(WaveformType current);
    std::string  waveformName(WaveformType w);
    std::string  paramName(SynthParam p);
    std::string  formatValue(SynthParam p);
    float        paramStep(SynthParam p);
    float&       paramRef(SynthParam p);
    float        paramMin(SynthParam p);
    float        paramMax(SynthParam p);
};
