#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <iostream>

#include <csignal>
#include <pthread.h>
#include <unistd.h>

#include "AudioSource/MidiManager.hpp"
#include "AudioSource/SynthAudioSource.hpp"
#include "Control/OscController.hpp"
#include "Hardware/HardwareController.hpp"

int main(int argc, char *argv[])
{
    // 0. Modo de execução. Sob systemd (headless) o stdin é /dev/null, então
    //    std::cin.get() retornaria EOF na hora e o processo sairia em loop.
    //    Nesse caso bloqueamos esperando SIGINT/SIGTERM. Precisa mascarar os
    //    sinais ANTES de criar qualquer thread (áudio/OSC/hardware) pra que a
    //    entrega vá pra sigwait da main.
    const bool interactive = isatty(STDIN_FILENO);
    sigset_t termSignals;
    sigemptyset(&termSignals);
    sigaddset(&termSignals, SIGINT);
    sigaddset(&termSignals, SIGTERM);
    if (!interactive)
        pthread_sigmask(SIG_BLOCK, &termSignals, nullptr);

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

    // 3. OSC controller
    OscController osc(synthEngine, midiMessageCollector);
    if (!osc.start()) {
        std::cerr << "Failed to start OSC controller" << std::endl;
        return 1;
    }

    // 4. Hardware controller (LCD + botões)
    HardwareController hw(&synthEngine);
    hw.setOscController(&osc);    // botões físicos → feedback ao backend
    osc.setHardwareController(&hw); // backend/front → LCD reflete mudança
    hw.start();

    // 5. Audio device
    juce::AudioDeviceManager audioDeviceManager;
    audioDeviceManager.initialiseWithDefaultDevices(0, 2);
    audioDeviceManager.addAudioCallback(&synthEngine);

    if (interactive) {
        std::cout << "Synth running. Press Enter to stop." << std::endl;
        std::cin.get();
    } else {
        std::cout << "Synth running headless. Waiting for SIGINT/SIGTERM to stop."
                  << std::endl;
        int received = 0;
        sigwait(&termSignals, &received);
    }

    // 6. Shutdown
    osc.stop();
    hw.stop();
    audioDeviceManager.removeAudioCallback(&synthEngine);

    return 0;
}
