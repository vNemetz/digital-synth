#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <iostream>
#include <limits> // Added for safer cin.ignore()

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

	WaveformType wave2;
	if (waveInput2 == 0)
		wave2 = WaveformType::Sine;
	else if (waveInput2 == 1)
		wave2 = WaveformType::Square;
	else if (waveInput2 == 2)
		wave2 = WaveformType::Sawtooth;
	else
		wave2 = WaveformType::Triangle;

	// --- Amplitude Envelope Selection ---
	float aA, aD, aS, aR;
	std::cout << "\n--- Amplitude Envelope ---\n";
	std::cout << "Enter Attack, Decay, Sustain, Release separated by spaces\n";
	std::cout << "(Example: 0.01 0.2 0.8 0.5): ";
	std::cin >> aA >> aD >> aS >> aR;

	// --- Filter Envelope Selection ---
	float fA, fD, fS, fR;
	std::cout << "\n--- Filter Envelope ---\n";
	std::cout << "Enter Attack, Decay, Sustain, Release separated by spaces\n";
	std::cout << "(Example: 0.1 0.5 0.1 1.0): ";
	std::cin >> fA >> fD >> fS >> fR;

	// --- Low-Pass Filter Selection ---
	float cutoff, envDepth, resonance;
	std::cout << "\n--- Low-Pass Filter ---\n";
	std::cout << "Enter Base Cutoff (Hz), Env Depth (Hz), and Resonance (0.0-0.99)\n";
	std::cout << "(Example: 150 6000 0.8): ";
	std::cin >> cutoff >> envDepth >> resonance;

	// Clear the newline character left in the buffer so std::cin.get() at the end works correctly
	std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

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
	synthEngine.setAmplitudeEnvParams(aA, aD, aS, aR);
	synthEngine.setFilterEnvParams(fA, fD, fS, fR);
	synthEngine.setLpfParams(cutoff, envDepth, resonance);

	// Initialize with 0 input channels and 2 output channels (Stereo)
	audioDeviceManager.initialiseWithDefaultDevices(0, 2);
	audioDeviceManager.addAudioCallback(&synthEngine);

	std::cout << "\nPolyphonic Synth is running! Play some chords... Press Enter to stop." << std::endl;
	std::cin.get();

	// 5. Safe Shutdown
	audioDeviceManager.removeAudioCallback(&synthEngine);

	return 0;
}