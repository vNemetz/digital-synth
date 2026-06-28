#include "AudioSource/Voice.hpp"
#include "AudioSource/MidiManager.hpp"
#include "AudioManipulation/AdsrEnvelope.hpp"


void Voice::setSampleRate(double newSampleRate){
  this->sampleRate = newSampleRate;

  ampEnvelope.setSampleRate(newSampleRate);
  filterEnvelope.setSampleRate(newSampleRate);
}

void Voice::setOscillatorsWaveforms(WaveformType wave1, WaveformType wave2){
  osc1.waveform = wave1;
  osc2.waveform = wave2;
}

void Voice::setFilterMode(FilterMode mode){
  filterMode = mode;
}

void Voice::setAmplitudeEnvelopeParams(float attack, float decay, float sustain, float release){
  ampEnvelope.setParams(attack, decay, sustain, release);
};

void Voice::setFilterEnvelopeParams(float attack, float decay, float sustain, float release){
    filterEnvelope.setParams(attack, decay, sustain, release);
}

void Voice::setLowPassFilterParams(float baseCutoff, float envDepth, float resonance){
  lowPassFilter.setParams(baseCutoff, envDepth, resonance);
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
    filterEnvelope.triggerNoteOn();
}

void Voice::triggerNoteOff(){
  ampEnvelope.triggerNoteOff();
  filterEnvelope.triggerNoteOff();
}

float Voice::calculateOscillatorSignal(Oscillator& osc){
  float rawOscillator = 0.0f;

  //Uses linear interpolation for sine calculus: sample = y_1 +fraction * (y_2 - y_1)
  if (osc.waveform == WaveformType::Sine) {
    //Map the 0.0 -> 1.0 phase to the 0.0 -> 1024.0 table space
    float tablePosition = osc.currentPhase * (float)SineTable::TABLE_SIZE;

    //Extract the integer index for the left-side sample
    int index1 = (int)tablePosition;

    //Find the right-side sample index, wrapping to 0 instantly using a bitwise mask
    int index2 = (index1 + 1) & (SineTable::TABLE_SIZE - 1); 

    //Calculate the precise fraction between the two points
    float fraction = tablePosition - (float)index1;

    //Linear Interpolation: Blend between the two table entries
    rawOscillator = gSineTable.table[index1] + fraction * (gSineTable.table[index2] - gSineTable.table[index1]);}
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

  //Calculate both raw signal 
  float sample1 = calculateOscillatorSignal(osc1);
  float sample2 = calculateOscillatorSignal(osc2);

  float mixedOscillators = sample1 + sample2;

  float filteredSample = mixedOscillators;

  if (filterMode == FilterMode::LowPass) {
    //Calculate dynamic cutoff
    float filterEnvMultiplier = filterEnvelope.getNextFactor();
    float currentCutoff = lowPassFilter.baseCutoff + (lowPassFilter.filterEnvDepth * filterEnvMultiplier);

    //Apply the filter
    filteredSample = lowPassFilter.process(mixedOscillators, currentCutoff, sampleRate);
  }

  //Calculate amplitude envelope
  float ampEnvMultiplier = ampEnvelope.getNextFactor();
    
  //Returns applied Amplitude ADSR envelope to LPF sample 
  return filteredSample * ampEnvMultiplier;
}
