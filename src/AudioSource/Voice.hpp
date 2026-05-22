#pragma once

#include <juce_core/juce_core.h>
#include <AudioManipulation/AdsrEnvelope.hpp>
#include <cmath>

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
  AdsrEnvelope filterEnvelope;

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

};