#include "AudioManipulation/AdsrEnvelope.hpp"
#include <algorithm>

namespace {
constexpr float MIN_TIME_SECONDS = 0.001f;
}

AdsrEnvelope::AdsrEnvelope(float _attack, float _decay, float _sustain, float _release):
attackTime(_attack), decayTime(_decay), sustainLevel(_sustain), releaseTime(_release){}

void AdsrEnvelope::setParams(float _attack, float _decay, float _sustain, float _release){
    this->attackTime = std::max(_attack, MIN_TIME_SECONDS);
    this->decayTime = std::max(_decay, MIN_TIME_SECONDS);
    this->sustainLevel = std::clamp(_sustain, 0.0f, 1.0f);
    this->releaseTime = std::max(_release, MIN_TIME_SECONDS);
    calculateRates();
}

void AdsrEnvelope::setSampleRate(double newSampleRate){
  this->sampleRate = newSampleRate;
  calculateRates();
}

void AdsrEnvelope::calculateRates(){
  if (this->sampleRate > 0.0) {
    attackRate = 1.0f / (std::max(attackTime, MIN_TIME_SECONDS) * (float)sampleRate);
    decayRate = (1.0f - sustainLevel) / (std::max(decayTime, MIN_TIME_SECONDS) * (float)sampleRate);
    releaseTimeInSamples = std::max(releaseTime, MIN_TIME_SECONDS) * (float)sampleRate;
  }
}

void AdsrEnvelope::triggerNoteOn(){this->envelopeState = EnvelopeState::Attack;}

void AdsrEnvelope::triggerNoteOff(){
    releaseRate = envelopeLevel / releaseTimeInSamples;
    this->envelopeState = EnvelopeState::Release;
}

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
        if (envelopeLevel <= 0.00001f) {
            envelopeLevel = 0.0f;
            envelopeState = EnvelopeState::Idle;
        }
    }

    return envelopeLevel;
}
