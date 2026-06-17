#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <iostream>
#include <limits> // Added for safer cin.ignore()
#include <cstdlib>

#include "AudioSource/MidiManager.hpp"
#include "AudioSource/SynthAudioSource.hpp"
#include "Control/OscController.hpp"

namespace {
WaveformType waveFromIndex(int input) {
	if (input == 1) return WaveformType::Square;
	if (input == 2) return WaveformType::Sawtooth;
	if (input == 3) return WaveformType::Triangle;
	return WaveformType::Sine;
}
}

int main(int argc, char *argv[])
{
	// 1. Initialize MIDI Handlers
	juce::MidiMessageCollector midiMessageCollector;
	MidiManager midiManager(&midiMessageCollector);

	WaveformType wave1 = waveFromIndex(argc > 1 ? std::atoi(argv[1]) : 0);
	WaveformType wave2 = wave1;

	// 3. Intelligent MIDI Hardware Initialization
	auto availableMidiDevices = juce::MidiInput::getAvailableDevices();

	if (availableMidiDevices.isEmpty())
	{
		std::cout << "Warning: No USB MIDI keyboard detected!" << std::endl;
	}
	else
	{
		std::cout << "\nMIDI Devices detected:" << std::endl;
		int targetDeviceIndex = 0; // Safe fallback

		for (int i = 0; i < availableMidiDevices.size(); ++i)
		{
			std::cout << "  [" << i << "] " << availableMidiDevices[i].name << std::endl;

			// Look for the first device that is NOT the virtual "Midi Through"
			if (!availableMidiDevices[i].name.containsIgnoreCase("Through"))
			{
				targetDeviceIndex = i;
				break; // Found the real hardware!
			}
		}
		// Open the physical hardware port
		midiManager.openDevice(targetDeviceIndex);
	}

	// 4. Start the Audio Engine
	juce::AudioDeviceManager audioDeviceManager;

	// Instantiate your newly refactored Band Manager
	SynthAudioSource synthEngine(wave1, wave2, &midiMessageCollector);

	// Apply all the newly gathered parameters to the synth engine!
	synthEngine.setMasterVolume(0.8f);
	synthEngine.setAmplitudeEnvParams(0.05f, 0.2f, 0.65f, 0.4f);
	synthEngine.setFilterEnvParams(0.1f, 0.5f, 0.1f, 1.0f);
	synthEngine.setLpfParams(1200.0f, 5000.0f, 0.3f);

	OscController oscController(synthEngine, midiMessageCollector);
	oscController.start();

	// Initialize with 0 input channels and 2 output channels (Stereo)
	audioDeviceManager.initialiseWithDefaultDevices(0, 2);
	audioDeviceManager.addAudioCallback(&synthEngine);

	std::cout << "\nPolyphonic Synth is running. MIDI and OSC are enabled. Press Enter to stop." << std::endl;
	std::cin.get();

	// 5. Safe Shutdown
	audioDeviceManager.removeAudioCallback(&synthEngine);

	return 0;
}
