#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <iostream>

#include "AudioSource/MidiManager.hpp"
#include "AudioSource/SynthAudioSource.hpp"

int main(int argc, char *argv[])
{
	// 1. Initialize MIDI Handlers
	juce::MidiMessageCollector midiMessageCollector;
	MidiManager midiManager(&midiMessageCollector);

	// --- Waveform 1 Selection ---
	int waveInput1 = 0;
	std::cout << "Select Oscillator 1 (0=Sine, 1=Square, 2=Sawtooth, 3=Triangle): ";
	std::cin >> waveInput1;

	WaveformType wave1;
	if (waveInput1 == 0)
		wave1 = WaveformType::Sine;
	else if (waveInput1 == 1)
		wave1 = WaveformType::Square;
	else if (waveInput1 == 2)
		wave1 = WaveformType::Sawtooth;
	else
		wave1 = WaveformType::Triangle;

	// --- Waveform 2 Selection ---
	int waveInput2 = 0;
	std::cout << "Select Oscillator 2 (0=Sine, 1=Square, 2=Sawtooth, 3=Triangle): ";
	std::cin >> waveInput2;
	std::cin.ignore();

	WaveformType wave2;
	if (waveInput2 == 0)
		wave2 = WaveformType::Sine;
	else if (waveInput2 == 1)
		wave2 = WaveformType::Square;
	else if (waveInput2 == 2)
		wave2 = WaveformType::Sawtooth;
	else
		wave2 = WaveformType::Triangle;

	// 3. Intelligent MIDI Hardware Initialization
	auto availableMidiDevices = juce::MidiInput::getAvailableDevices();

	if (availableMidiDevices.isEmpty())
	{
		std::cout << "Warning: No USB MIDI keyboard detected!" << std::endl;
	}
	else
	{
		std::cout << "MIDI Devices detected:" << std::endl;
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

	// Initialize with 0 input channels and 2 output channels (Stereo)
	audioDeviceManager.initialiseWithDefaultDevices(0, 2);
	audioDeviceManager.addAudioCallback(&synthEngine);

	std::cout << "Polyphonic Synth is running! Play some chords... Press Enter to stop." << std::endl;
	std::cin.get();

	// 5. Safe Shutdown
	audioDeviceManager.removeAudioCallback(&synthEngine);

	return 0;
}