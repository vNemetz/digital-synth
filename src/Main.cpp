#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <iostream>

#include "AudioSource/MidiManager.hpp"
#include "AudioSource/SynthAudioSource.hpp"
#include "Hardware/HardwareController.hpp"

int main(int argc, char *argv[])
{
    // 1. MIDI
    juce::MidiMessageCollector midiMessageCollector;
    MidiManager midiManager(&midiMessageCollector);

    auto availableMidiDevices = juce::MidiInput::getAvailableDevices();
    if (availableMidiDevices.isEmpty()) {
        std::cout << "Warning: No USB MIDI keyboard detected!" << std::endl;
    } else {
        std::cout << "MIDI Devices detected:" << std::endl;
        int targetDeviceIndex = 0;
        for (int i = 0; i < availableMidiDevices.size(); ++i) {
            std::cout << "  [" << i << "] " << availableMidiDevices[i].name << std::endl;
            if (!availableMidiDevices[i].name.containsIgnoreCase("Through")) {
                targetDeviceIndex = i;
                break;
            }
        }
        midiManager.openDevice(targetDeviceIndex);
    }

    // 2. Synth engine com valores padrão
    SynthAudioSource synthEngine(WaveformType::Sine, WaveformType::Sine, &midiMessageCollector);
    synthEngine.setAmplitudeEnvParams(0.10f, 0.20f, 0.70f, 0.50f);
    synthEngine.setFilterEnvParams(0.10f, 0.50f, 0.10f, 1.00f);
    synthEngine.setLpfParams(200.0f, 5000.0f, 0.70f);
    synthEngine.setMasterVolume(0.15f);
    synthEngine.setOscMix(0.50f);

    // 3. Hardware controller (LCD + botões)
    HardwareController hw(&synthEngine);
    hw.start();

    // 4. Audio device
    juce::AudioDeviceManager audioDeviceManager;
    audioDeviceManager.initialiseWithDefaultDevices(0, 2);
    audioDeviceManager.addAudioCallback(&synthEngine);

    std::cout << "Synth running. Press Enter to stop." << std::endl;
    std::cin.get();

    // 5. Shutdown
    hw.stop();
    audioDeviceManager.removeAudioCallback(&synthEngine);

    return 0;
}
