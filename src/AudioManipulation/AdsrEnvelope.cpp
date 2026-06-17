#include "AudioManipulation/AdsrEnvelope.hpp"

AdsrEnvelope::AdsrEnvelope(float _attack, float _decay, float _sustain, float _release):
attackTime(_attack), decayTime(_decay), sustainLevel(_sustain), releaseTime(_release){}

void AdsrEnvelope::setParams(float _attack, float _decay, float _sustain, float _release){
    this->attackTime = _attack;
    this->decayTime = _decay;
    this->sustainLevel = _sustain;
    this->releaseTime = _release;
}

void AdsrEnvelope::setSampleRate(double newSampleRate){
  this->sampleRate = newSampleRate;
  calculateRates();
}

void AdsrEnvelope::calculateRates(){
  if (this->sampleRate > 0.0) {
    attackRate = 1.0f / (attackTime * sampleRate);
    decayRate = (1.0f - sustainLevel) / (decayTime * sampleRate);
    releaseRate = sustainLevel / (releaseTime * sampleRate);
  }
}

void AdsrEnvelope::triggerNoteOn(){this->envelopeState = EnvelopeState::Attack;}

void AdsrEnvelope::triggerNoteOff(){this->envelopeState = EnvelopeState::Release;}

float AdsrEnvelope::getNextFactor() {
    if (envelopeState == EnvelopeState::Attack) {
        envelopeLevel += attackRate;
        if (envelopeLevel >= 1.0f) {
            envelopeLevel = 1.0f;
            envelopeState = EnvelopeState::Decay;
        }
    }
    else if (envelopeState == EnvelopeState::Decay) {
        envelopeLevel -= decayRate;
        if (envelopeLevel <= sustainLevel) {
            envelopeLevel = sustainLevel;
            envelopeState = EnvelopeState::Sustain;
        }
    }
    else if (envelopeState == EnvelopeState::Sustain) {
        // Sustain just holds the current level, no math needed
    }
    else if (envelopeState == EnvelopeState::Release) {
        envelopeLevel -= releaseRate;
        if (envelopeLevel <= 0.0f) {
            envelopeLevel = 0.0f;
            envelopeState = EnvelopeState::Idle;
        }
    }

    return envelopeLevel;
}