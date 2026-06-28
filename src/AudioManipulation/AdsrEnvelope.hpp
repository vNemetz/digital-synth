#pragma once

// The 5 possible states of our envelope
enum class EnvelopeState { Idle, Attack, Decay, Sustain, Release };

class AdsrEnvelope{
private:
  EnvelopeState envelopeState = EnvelopeState::Idle;

  float envelopeLevel = 0.0f; // The current volume multiplier (0.0f to 1.0f)

  // 4 User-Controllable Parameters (Default values in seconds/level)
  float attackTime = 0.1f;   // seconds to reach peak
  float decayTime = 0.2f;    // seconds to drop to sustain
  float sustainLevel = 0.7f; // target volume level (0.0f to 1.0f)
  float releaseTime = 0.5f;  // seconds to fade to silence

  // Step sizes calculated per sample
  float attackRate = 0.0f;
  float decayRate = 0.0f;
  float releaseRate = 0.0f;
  float releaseTimeInSamples = 1.0f;

  double sampleRate = 44100.0;
  void calculateRates();

public:

  AdsrEnvelope() = default;
  AdsrEnvelope(float attack, float decay, float sustain, float release);
  ~AdsrEnvelope() = default;

  void setParams(float attack, float decay, float sustain, float release);
  void setSampleRate(double newSampleRate);

  EnvelopeState getCurrentState() const { return envelopeState; }

  float getAttack()  const { return attackTime; }
  float getDecay()   const { return decayTime; }
  float getSustain() const { return sustainLevel; }
  float getRelease() const { return releaseTime; }

  void triggerNoteOn();
  void triggerNoteOff();
  float getNextFactor();
};
