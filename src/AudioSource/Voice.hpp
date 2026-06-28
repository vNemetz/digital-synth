#pragma once

#include <cmath>
#include <juce_core/juce_core.h>

#include <AudioManipulation/AdsrEnvelope.hpp>
#include <AudioManipulation/StateVariableFilter.hpp>


struct SineTable {
    static constexpr int TABLE_SIZE = 1024;
    float table[TABLE_SIZE];

    SineTable() {
        // Calculate the sine wave ONCE at startup
        for (int i = 0; i < TABLE_SIZE; ++i) {
            table[i] = std::sin(2.0f * (float)M_PI * (float)i / (float)TABLE_SIZE);
        }
    }
};

// This instantiates the table once globally when the application loads
static const SineTable gSineTable;

enum class WaveformType {
    Sine,
    Square,
    Sawtooth,
    Triangle,
		WhiteNoise,
};

struct Oscillator{
  WaveformType waveform = WaveformType::Sine;
  float currentPhase = 0.0f;
  float phaseIncrement = 0.0f;
  float mixLevel = 0.25f;
};

class Voice {

private:
  //Two waves for each voice
  Oscillator osc1;
  Oscillator osc2;

  AdsrEnvelope ampEnvelope;

  StateVariableFilter lowPassFilter;
  AdsrEnvelope filterEnvelope;

  float baseCutoff = 200.0f;
  float filterEnvDepth = 5000.0f;
  float filterResonance = 0.7f;

  FilterMode filterMode = FilterMode::LowPass;

  double sampleRate = 0.0;

  bool isActive = false;
  int currentMidiNote = -1;

  juce::Random randomGenerator;


  float calculateOscillatorSignal(Oscillator& osc);

public:
  Voice() = default;
  ~Voice() = default;

  void setSampleRate(double newSampleRate);
  void triggerNoteOn(int midiNoteNumber);
  void triggerNoteOff();

  float getNextSample();

  bool getIsActive(){return this->isActive;}
  int getCurrentMidiNote(){return this->currentMidiNote;}

  void setOscillatorsWaveforms(WaveformType wave1, WaveformType wave2);
  void setAmplitudeEnvelopeParams(float attack, float decay, float sustain, float release);
  void setFilterEnvelopeParams(float attack, float decay, float sustain, float release);
  void setLowPassFilterParams(float baseCutoff, float envDepth, float resonance);
  void setFilterMode(FilterMode mode);
  void setOscMix(float mix) {
    osc1.mixLevel = std::clamp(mix, 0.0f, 1.0f);
    osc2.mixLevel = std::clamp(1.0f - mix, 0.0f, 1.0f);
  }
};