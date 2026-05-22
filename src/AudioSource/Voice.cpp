#include "AudioSource/Voice.hpp"
#include "AudioSource/MidiManager.hpp"
#include "AudioManipulation/AdsrEnvelope.hpp"


void Voice::setSampleRate(double newSampleRate){
  this->sampleRate = newSampleRate;
  ampEnvelope.setSampleRate(newSampleRate);
}

void Voice::setOscillatorsWaveforms(WaveformType wave1, WaveformType wave2){
  osc1.waveform = wave1;
  osc2.waveform = wave2;
}


void Voice::triggerNoteOn(int midiNoteNumber){
    this->currentMidiNote = midiNoteNumber;
    this->isActive = true;

    // Calculate the pitch
    if (sampleRate > 0.0) {
        float targetFrequency = (float) juce::MidiMessage::getMidiNoteInHertz(midiNoteNumber);
        
        // Give both oscillators the same pitch for now
        osc1.phaseIncrement = targetFrequency / sampleRate;
        osc2.phaseIncrement = targetFrequency / sampleRate;
    }

    // Wake up the envelope
    ampEnvelope.triggerNoteOn();
}

void Voice::triggerNoteOff(){
  ampEnvelope.triggerNoteOff();
}

float Voice::calculateOscillatorSignal(Oscillator& osc){
  float rawOscillator = 0.0f;

  if (osc.waveform == WaveformType::Sine) {
      rawOscillator = (float) std::sin(osc.currentPhase * 2 * M_PI);
  }
  else if (osc.waveform == WaveformType::Square) {
      if (osc.currentPhase > 0.5f) rawOscillator = 1.0f;
      else rawOscillator = -1.0f;
  }
  else if (osc.waveform == WaveformType::Sawtooth) {
    rawOscillator = (float)((osc.currentPhase * 2.0f) - 1.0f);
  }
  else if (osc.waveform == WaveformType::Triangle) {
    if (osc.currentPhase < 0.5f) { rawOscillator = (float)((osc.currentPhase * 4.0f) - 1.0f); }
    else { rawOscillator = (float)(3.0f - (osc.currentPhase * 4.0f)); }
  }
  else if(osc.waveform == WaveformType::WhiteNoise){
    rawOscillator = (randomGenerator.nextFloat() * 2.0f) - 1.0f;
  }

  osc.currentPhase += osc.phaseIncrement;
  if (osc.currentPhase >= 1.0f) {
    osc.currentPhase -= 1.0f;
  }

  return rawOscillator * osc.mixLevel;
}

float Voice::getNextSample(){
//Check if the envelope completely finished its Release phase
  if (ampEnvelope.getCurrentState() == EnvelopeState::Idle) {
    this->isActive = false; // Tell the manager this voice is ready for a new note
    this->currentMidiNote = -1;
    return 0.0f;
  }

  //Calculate both signal
  float sample1 = calculateOscillatorSignal(osc1);
  float sample2 = calculateOscillatorSignal(osc2);

  //Mix and apply envelope
  float currentEnvMultiplier = ampEnvelope.getNextFactor();
    
  return (sample1 + sample2) * currentEnvMultiplier;
}

