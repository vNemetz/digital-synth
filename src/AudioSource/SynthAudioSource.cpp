#include "AudioSource/SynthAudioSource.hpp"
#include <algorithm>
#include <cmath>

SynthAudioSource::SynthAudioSource(WaveformType wave1, WaveformType wave2, juce::MidiMessageCollector* collector){
  setCollector(collector);
  pendingWave1.store(static_cast<int>(wave1), std::memory_order_relaxed);
  pendingWave2.store(static_cast<int>(wave2), std::memory_order_relaxed);
  for (int i = 0; i < NUM_VOICES; ++i) {
      voices[i].setOscillatorsWaveforms(wave1, wave2); 
  }
}

void SynthAudioSource::audioDeviceIOCallbackWithContext(
  const float *const *inputChannelData,
  int numInputChannels,
  float *const *outputChannelData,
  int numOutputChannels,
  int numSamples,
  const juce::AudioIODeviceCallbackContext &context)
{ 
  applyPendingParameterChanges();

  juce::MidiBuffer incomingMidi;
  // Scoop the messages out of the waiting room
  if(collectorToFeed != nullptr) {
    collectorToFeed->removeNextBlockOfMessages(incomingMidi, numSamples);
  }

  //Process the MIDI data
  processMidi(incomingMidi);

  //Generates the audio
  for(int i = 0; i < numSamples; i++){
    float currentSample = 0.0f;

    // Ask all 4 voices for their current audio and mix it together!
    for (int v = 0; v < NUM_VOICES; ++v) {
      if (voices[v].getIsActive()) {
        currentSample += voices[v].getNextSample();
      }
    }
    // Master Volume: lower it so playing 4 notes at once doesn't distort
    currentSample *= masterVolume.load(std::memory_order_relaxed);
    

    for(int j = 0; j < numOutputChannels; ++j){
      outputChannelData[j][i] = currentSample;
    }
  }
}

void SynthAudioSource::audioDeviceAboutToStart (juce::AudioIODevice* device){
  this->sampleRate = device->getCurrentSampleRate();
    
  // Tell all 4 voices the sample rate
  for (int i = 0; i < NUM_VOICES; ++i) {
    voices[i].setSampleRate(this->sampleRate);
  }

  if (collectorToFeed != nullptr) {
    collectorToFeed->reset(this->sampleRate);
  }
}

void SynthAudioSource::audioDeviceStopped(){}

void SynthAudioSource::processMidi(juce::MidiBuffer& midiMessages){
for (const juce::MidiMessageMetadata& metadata : midiMessages) {
    juce::MidiMessage message = metadata.getMessage();

    if (message.isNoteOn()) {
      int noteNumber = message.getNoteNumber();
      bool voiceAllocated = false;
      
      //Find a free voice
      for (int i = 0; i < NUM_VOICES; i++) {
        if (!voices[i].getIsActive()) { 
          voices[i].triggerNoteOn(noteNumber);
          voiceAllocated = true;
          break; // Stop searching so we don't trigger all 4 voices at once.
        }
      }

      if(!voiceAllocated){
        //Steal a note
        voices[nextVoiceToSteal].triggerNoteOn(noteNumber);

        nextVoiceToSteal++;
        if(nextVoiceToSteal >= NUM_VOICES){ nextVoiceToSteal = 0;}
      }
    }
    else if (message.isNoteOff()) {
      int noteNumber = message.getNoteNumber();

      //Find the busy voice
      for (int i = 0; i < NUM_VOICES; i++) {
        if (voices[i].getCurrentMidiNote() == noteNumber) { 
          voices[i].triggerNoteOff();
        }
      }
    }
  }
}


void SynthAudioSource::setCollector(juce::MidiMessageCollector* collector){
  if(collector == nullptr) return;
  this->collectorToFeed = collector;
};

void SynthAudioSource::setMasterVolume(float normalizedVolume){
  masterVolume.store(std::clamp(normalizedVolume, 0.0f, 1.0f), std::memory_order_relaxed);
}

void SynthAudioSource::setOscillatorWaveforms(WaveformType wave1, WaveformType wave2){
  pendingWave1.store(static_cast<int>(wave1), std::memory_order_relaxed);
  pendingWave2.store(static_cast<int>(wave2), std::memory_order_relaxed);
  parametersDirty.store(true, std::memory_order_release);
}

void SynthAudioSource::setFilterMode(FilterMode mode){
  pendingFilterMode.store(static_cast<int>(mode), std::memory_order_relaxed);
  parametersDirty.store(true, std::memory_order_release);
}

void SynthAudioSource::setAmplitudeEnvParams( float attack, float decay, float sustain, float release){
   pendingAmpAttack.store(attack, std::memory_order_relaxed);
   pendingAmpDecay.store(decay, std::memory_order_relaxed);
   pendingAmpSustain.store(sustain, std::memory_order_relaxed);
   pendingAmpRelease.store(release, std::memory_order_relaxed);
   parametersDirty.store(true, std::memory_order_release);
};

void SynthAudioSource::setFilterEnvParams(float attack, float decay, float sustain, float release){
  pendingFilterAttack.store(attack, std::memory_order_relaxed);
  pendingFilterDecay.store(decay, std::memory_order_relaxed);
  pendingFilterSustain.store(sustain, std::memory_order_relaxed);
  pendingFilterRelease.store(release, std::memory_order_relaxed);
  parametersDirty.store(true, std::memory_order_release);
}

void SynthAudioSource::setLpfParams(float baseCutoff, float envDepth, float resonance){
  pendingFilterCutoff.store(baseCutoff, std::memory_order_relaxed);
  pendingFilterEnvDepth.store(envDepth, std::memory_order_relaxed);
  pendingFilterResonance.store(resonance, std::memory_order_relaxed);
  parametersDirty.store(true, std::memory_order_release);
}

void SynthAudioSource::applyPendingParameterChanges(){
  if (!parametersDirty.exchange(false, std::memory_order_acq_rel)) {
    return;
  }

  const auto wave1 = static_cast<WaveformType>(pendingWave1.load(std::memory_order_relaxed));
  const auto wave2 = static_cast<WaveformType>(pendingWave2.load(std::memory_order_relaxed));
  const auto filterMode = static_cast<FilterMode>(pendingFilterMode.load(std::memory_order_relaxed));

  const float ampAttack = pendingAmpAttack.load(std::memory_order_relaxed);
  const float ampDecay = pendingAmpDecay.load(std::memory_order_relaxed);
  const float ampSustain = pendingAmpSustain.load(std::memory_order_relaxed);
  const float ampRelease = pendingAmpRelease.load(std::memory_order_relaxed);

  const float filterAttack = pendingFilterAttack.load(std::memory_order_relaxed);
  const float filterDecay = pendingFilterDecay.load(std::memory_order_relaxed);
  const float filterSustain = pendingFilterSustain.load(std::memory_order_relaxed);
  const float filterRelease = pendingFilterRelease.load(std::memory_order_relaxed);

  const float filterCutoff = pendingFilterCutoff.load(std::memory_order_relaxed);
  const float filterEnvDepth = pendingFilterEnvDepth.load(std::memory_order_relaxed);
  const float filterResonance = pendingFilterResonance.load(std::memory_order_relaxed);

  for (int i = 0; i < NUM_VOICES; ++i) {
    voices[i].setOscillatorsWaveforms(wave1, wave2);
    voices[i].setFilterMode(filterMode);
    voices[i].setAmplitudeEnvelopeParams(ampAttack, ampDecay, ampSustain, ampRelease);
    voices[i].setFilterEnvelopeParams(filterAttack, filterDecay, filterSustain, filterRelease);
    voices[i].setLowPassFilterParams(filterCutoff, filterEnvDepth, filterResonance);
  }
}
