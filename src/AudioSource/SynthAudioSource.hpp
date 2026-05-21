#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>


enum class WaveformType {
    Sine,
    Square,
    Sawtooth,
    Triangle,
		WhiteNoise,
};

class SynthAudioSource : public juce::AudioIODeviceCallback{
private:
	double currentPhase = 0.0f;
  double phaseIncrement = 0.0f;
	WaveformType waveform = WaveformType::Sine;
	double sampleRate = 0.0f;

	/*Envelope Section*/
    // The 5 possible states of our envelope
    enum class EnvelopeState { Idle, Attack, Decay, Sustain, Release };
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
	/*=========================================================================*/
	
	juce::MidiMessageCollector *collectorToFeed = nullptr;

	juce::Random randomGenerator;

	void processMidi(juce::MidiBuffer& midiMessages);
	
public: 

	SynthAudioSource(WaveformType waveform, juce::MidiMessageCollector* collector);
	void audioDeviceIOCallbackWithContext (
    const float* const* inputChannelData,
		int numInputChannels,
	  float* const* outputChannelData,
		int numOutputChannels,
		int numSamples,
		const juce::AudioIODeviceCallbackContext& context) override;

		float getNextEnvelopeSample();

	void audioDeviceAboutToStart (juce::AudioIODevice* device) override;
	void audioDeviceStopped() override;
	void setCollector(juce::MidiMessageCollector* collector);


};