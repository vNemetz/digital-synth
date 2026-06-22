#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

#include "AudioSource/Voice.hpp"


class SynthAudioSource : public juce::AudioIODeviceCallback{
private:
	//Creates 4 distinct voinces (4-polyphony)
	static constexpr int NUM_VOICES = 4;
  Voice voices[NUM_VOICES];

	//The note that will be removed if we play a 5th note while 4 are already ringing
	int nextVoiceToSteal = 0;

	double sampleRate = 0.0f;
  std::atomic<float> masterVolume { 0.15f };
  std::atomic<bool> parametersDirty { false };

  std::atomic<int> pendingWave1 { static_cast<int>(WaveformType::Sine) };
  std::atomic<int> pendingWave2 { static_cast<int>(WaveformType::Sine) };
  std::atomic<int> pendingFilterMode { static_cast<int>(FilterMode::LowPass) };

  std::atomic<float> pendingAmpAttack { 0.05f };
  std::atomic<float> pendingAmpDecay { 0.2f };
  std::atomic<float> pendingAmpSustain { 0.65f };
  std::atomic<float> pendingAmpRelease { 0.4f };

  std::atomic<float> pendingFilterAttack { 0.1f };
  std::atomic<float> pendingFilterDecay { 0.5f };
  std::atomic<float> pendingFilterSustain { 0.1f };
  std::atomic<float> pendingFilterRelease { 1.0f };

  std::atomic<float> pendingFilterCutoff { 1200.0f };
  std::atomic<float> pendingFilterEnvDepth { 5000.0f };
  std::atomic<float> pendingFilterResonance { 0.3f };

	juce::MidiMessageCollector *collectorToFeed = nullptr;

	void processMidi(juce::MidiBuffer& midiMessages);
	void applyPendingParameterChanges();
	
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
		void setMasterVolume(float normalizedVolume);
		void setOscillatorWaveforms(WaveformType wave1, WaveformType wave2);
		void setFilterMode(FilterMode mode);
		void setLpfParams(float baseCutoff, float envDepth, float resonance);
		void setAmplitudeEnvParams(float attack, float decay, float sustain, float release);
		void setFilterEnvParams(float attack, float decay, float sustain, float release);

		juce::MidiMessageCollector* getCollector() { return collectorToFeed; }

};
