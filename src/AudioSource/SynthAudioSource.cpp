#include "AudioSource/SynthAudioSource.hpp"
#include <cmath>

SynthAudioSource::SynthAudioSource(WaveformType wave1, WaveformType wave2, juce::MidiMessageCollector* collector){
  setCollector(collector);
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
    currentSample *= masterVolume;
    

    for(int j = 0; j < numOutputChannels; ++j){
      outputChannelData[j][i] = currentSample;
    }
  }
}

void SynthAudioSource::audioDeviceAboutToStart (juce::AudioIODevice* device){
  this->sampleRate = device->getCurrentSampleRate();

  // O MidiMessageCollector precisa saber a taxa de amostragem real ANTES de
  // qualquer removeNextBlockOfMessages — senão ele usa uma taxa-sentinela e o
  // timing das notas (teclado E navegador/OSC) fica errado.
  if (collectorToFeed != nullptr)
    collectorToFeed->reset(this->sampleRate);

  // Tell all 4 voices the sample rate
  for (int i = 0; i < NUM_VOICES; ++i) {
    voices[i].setSampleRate(this->sampleRate);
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

void SynthAudioSource::setAmplitudeEnvParams( float attack, float decay, float sustain, float release){
   for (int i = 0; i < NUM_VOICES; ++i) {
    voices[i].setAmplitudeEnvelopeParams(attack, decay, sustain, release);
   }
};

void SynthAudioSource::setFilterEnvParams(float attack, float decay, float sustain, float release){
  for (int i = 0; i < NUM_VOICES; ++i) {
    voices[i].setFilterEnvelopeParams(attack, decay, sustain, release);
  }
}

void SynthAudioSource::setLpfParams(float baseCutoff, float envDepth, float resonance){
  for (int i = 0; i < NUM_VOICES; ++i) {
    voices[i].setLowPassFilterParams(baseCutoff, envDepth, resonance);
  }
}

void SynthAudioSource::setOscillatorsWaveforms(WaveformType wave1, WaveformType wave2){
  for (int i = 0; i < NUM_VOICES; ++i)
    voices[i].setOscillatorsWaveforms(wave1, wave2);
}

void SynthAudioSource::setMasterVolume(float volume){
  masterVolume = std::clamp(volume, 0.0f, 1.0f);
}

void SynthAudioSource::setOscMix(float mix){
  for (int i = 0; i < NUM_VOICES; ++i)
    voices[i].setOscMix(mix);
}

void SynthAudioSource::setFilterMode(FilterMode mode){
  for (int i = 0; i < NUM_VOICES; ++i)
    voices[i].setFilterMode(mode);
}
