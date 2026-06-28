#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include "AudioSource/Voice.hpp"


class SynthAudioSource : public juce::AudioIODeviceCallback{
private:
	//Creates 4 distinct voinces (4-polyphony)
	static constexpr int NUM_VOICES = 4;
  Voice voices[NUM_VOICES];

	//The note that will be removed if we play a 5th note while 4 are already ringing
	int nextVoiceToSteal = 0;

	double sampleRate = 0.0f;

	juce::MidiMessageCollector *collectorToFeed = nullptr;

	float masterVolume = 0.15f;

	void processMidi(juce::MidiBuffer& midiMessages);
	
public: 

	SynthAudioSource(WaveformType wave1, WaveformType wave2, juce::MidiMessageCollector* collector);
	~SynthAudioSource() override = default;

	void audioDeviceIOCallbackWithContext (
    const float* const* inputChannelData,
		int numInputChannels,
	  float* const* outputChannelData,
		int numOutputChannels,
		int numSamples,
		const juce::AudioIODeviceCallbackContext& context) override;

	void audioDeviceAboutToStart (juce::AudioIODevice* device) override;
	void audioDeviceStopped() override;

	void setCollector(juce::MidiMessageCollector* collector);
	void setLpfParams(float baseCutoff, float envDepth, float resonance);
	void setAmplitudeEnvParams(float attack, float decay, float sustain, float release);
	void setFilterEnvParams(float attack, float decay, float sustain, float release);
	void setOscillatorsWaveforms(WaveformType wave1, WaveformType wave2);
	void setMasterVolume(float volume);
	void setOscMix(float mix);
	void setFilterMode(FilterMode mode);

};