#pragma once
#include <juce_audio_devices/juce_audio_devices.h>
#include <atomic>
#include <thread>

class MidiManager : public juce::MidiInputCallback {
private:
  std::unique_ptr<juce::MidiInput> currentMidiInput;
  juce::MidiMessageCollector *collectorToFeed = nullptr;

  std::thread       pollThread;
  std::atomic<bool> running{false};
  juce::String      openedIdentifier;   // dispositivo aberto (vazio = nenhum)

  void pollLoop();
  bool tryOpenBestDevice();                              // abre o 1o teclado real
  static bool isRealDevice(const juce::MidiDeviceInfo &d);

public:
  MidiManager(juce::MidiMessageCollector* collector);
  ~MidiManager();

  // Inicia o monitor de hot-plug. Abre o teclado USB assim que ele aparecer e
  // reconecta se for removido/reinserido. Isso resolve a corrida de boot: como
  // serviço systemd, o synth sobe ANTES do USB enumerar — antes, o código
  // escaneava uma única vez e acabava abrindo a porta virtual "Midi Through",
  // que nunca recebe as teclas.
  void start();
  void stop();

  void setCollector(juce::MidiMessageCollector* collector);

  void handleIncomingMidiMessage(juce::MidiInput *source,
                                 const juce::MidiMessage &message) override;
};
