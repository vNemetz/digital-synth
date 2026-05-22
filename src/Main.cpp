#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <AudioSource/MidiManager.hpp>
#include <AudioSource/SynthAudioSource.hpp>

int main(int argc, char *argv[]) {

  juce::MidiMessageCollector midiMessageCollector;

  MidiManager midiManager(&midiMessageCollector);

  int waveform = 0;
  std::cout << "Select waveform (0=Sine, 1=Square, 2=Sawtooth, 3=Triangle, "
               "4=White Noise): ";
  std::cin >> waveform;
  std::cin.ignore();

  WaveformType wave;
  // --- NOVO BLOCO: INICIALIZAÇÃO MIDI INTELIGENTE ---
  auto availableMidiDevices = juce::MidiInput::getAvailableDevices();

  if (availableMidiDevices.isEmpty()) {
    std::cout << "Aviso: Nenhum teclado MIDI USB detectado!" << std::endl;
  } else {
    std::cout << "Dispositivos MIDI detectados:" << std::endl;
    int targetDeviceIndex = 0; // Fallback seguro

    for (int i = 0; i < availableMidiDevices.size(); ++i) {
      std::cout << "  [" << i << "] " << availableMidiDevices[i].name
                << std::endl;

      // Procura o primeiro dispositivo que NÃO seja o "Midi Through" virtual
      if (!availableMidiDevices[i].name.containsIgnoreCase("Through")) {
        targetDeviceIndex = i;
        break; // Achou o hardware real, pode parar a busca!
      }
    }

    // Abre a porta do hardware físico
    midiManager.openDevice(targetDeviceIndex);
  }
  if (waveform == 0)
    wave = WaveformType::Sine;
  else if (waveform == 1)
    wave = WaveformType::Square;
  else if (waveform == 2)
    wave = WaveformType::Sawtooth;
  else if (waveform == 3)
    wave = WaveformType::Triangle;
  else
    wave = WaveformType::WhiteNoise;
  juce::AudioDeviceManager audioDeviceManager;
  SynthAudioSource synthEngine(wave, &midiMessageCollector);

  audioDeviceManager.initialiseWithDefaultDevices(0, 2);
  audioDeviceManager.addAudioCallback(&synthEngine);

  std::cout << "Playing... press Enter to stop." << std::endl;
  std::cin.get();

  audioDeviceManager.removeAudioCallback(&synthEngine);

  return 0;
}
