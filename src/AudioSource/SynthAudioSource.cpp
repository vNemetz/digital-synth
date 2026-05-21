#include "AudioSource/SynthAudioSource.hpp"
#include <cmath>

SynthAudioSource::SynthAudioSource(WaveformType waveform, juce::MidiMessageCollector* collector){
  this->waveform = waveform;
  setCollector(collector);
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

    float currentEnvelopeFactor = getNextEnvelopeSample();

    //Only emmits sound if the synth is playing something  
    if(envelopeState != EnvelopeState::Idle){

      float rawOscillator = 0.0f;

      if(this->waveform == WaveformType::Sine){
        //Set the current value of output
        rawOscillator = (float) std::sin(currentPhase * 2 * M_PI);
      }
      else if(this->waveform == WaveformType::Square){
        if(currentPhase > 0.5f) rawOscillator = 1.0f;
        else{rawOscillator = -1.0f;}
      }
      else if(this->waveform == WaveformType::Sawtooth){
        rawOscillator = (float)((currentPhase * 2.0f) - 1.0f);
      }
      else if(this->waveform == WaveformType::Triangle){
        if(currentPhase < 0.5f){rawOscillator = (float)((currentPhase * 4.0f) - 1.0f);}
        else{rawOscillator = (float)(3.0f - (currentPhase * 4.0f) );}
      }
      else if(this->waveform == WaveformType::WhiteNoise){
        rawOscillator = (randomGenerator.nextFloat() * 2.0f) - 1.0f;
      }
      
      //Multiplies the raw wave by our fixed volume (0.2f) AND envelope
      currentSample = rawOscillator * 0.2f * currentEnvelopeFactor; 
    }

    for(int j = 0; j < numOutputChannels; j++){
      outputChannelData[j][i] = currentSample;
    }

    currentPhase += phaseIncrement;
    //Control the output maximum value
    if (currentPhase >= 1.0) {
      currentPhase -= 1.0;
    }
  }
}

void SynthAudioSource::audioDeviceAboutToStart (juce::AudioIODevice* device){
  this->sampleRate = device->getCurrentSampleRate();

  phaseIncrement = 440.0f / sampleRate; //Default pitch

  // Calculate how much to change per sample to finish the ramp in X seconds
    // Attack climbs from 0.0 to 1.0
    attackRate = 1.0f / (attackTime * sampleRate);
    
    // Decay falls from 1.0 down to the sustainLevel
    decayRate = (1.0f - sustainLevel) / (decayTime * sampleRate);
    
    // Release falls from whatever the current level is down to 0.0
    releaseRate = sustainLevel / (releaseTime * sampleRate);
}

void SynthAudioSource::audioDeviceStopped(){}

void SynthAudioSource::processMidi(juce::MidiBuffer& midiMessages){
  for(const juce::MidiMessageMetadata& metadata : midiMessages){
    juce::MidiMessage message = metadata.getMessage();

    //Sets the current frequency depending on the pressed MIDI note
    if(message.isNoteOn()){
      int noteNumber = message.getNoteNumber();
      float targetFrequency = (float) juce::MidiMessage::getMidiNoteInHertz(noteNumber);

      phaseIncrement = targetFrequency / sampleRate;

    // Start the Attack phase
    envelopeState = EnvelopeState::Attack;
    }

    //No note pressed: mutes the sound instantly
    else if(message.isNoteOff()){
      envelopeState = EnvelopeState::Release;
    }
  }
}


void SynthAudioSource::setCollector(juce::MidiMessageCollector* collector){
  if(collector == nullptr) return;
  this->collectorToFeed = collector;
};

float SynthAudioSource::getNextEnvelopeSample(){
  if(envelopeState == EnvelopeState::Attack){
    envelopeLevel += attackRate;
    if(envelopeLevel >= 1.0f){
      envelopeLevel = 1.0f;
      envelopeState = EnvelopeState::Decay;
    }
  }else if(envelopeState == EnvelopeState::Decay){
    envelopeLevel -= decayRate;
    if(envelopeLevel <= sustainLevel){
      envelopeLevel = sustainLevel;
      envelopeState = EnvelopeState::Sustain;
    }
  //Sustain does nothing to the math, just holds the wave amplitude
  }else if(envelopeState == EnvelopeState::Release){
    envelopeLevel -= releaseRate;
    if(envelopeLevel <= 0.0f){
      envelopeLevel = 0.0f;
      envelopeState = EnvelopeState::Idle;
    }
  }
  
  return envelopeLevel;
}