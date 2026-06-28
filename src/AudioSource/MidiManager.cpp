#include "MidiManager.hpp"

MidiManager::MidiManager(juce::MidiMessageCollector *collector) {
  setCollector(collector);
}

MidiManager::~MidiManager() {}

bool MidiManager::openDevice(int index) {
  // Pega a lista de todos os dispositivos MIDI plugados no Linux/Raspberry
  auto midiInputs = juce::MidiInput::getAvailableDevices();

  // Verifica se a lista está vazia ou se o índice pedido é inválido
  if (midiInputs.isEmpty() || index < 0 || index >= midiInputs.size()) {
    std::cerr << "Erro: Dispositivo MIDI nao encontrado no indice " << index
              << std::endl;
    return false;
  }

  // Abre a porta MIDI. Passamos 'this' porque esta classe herda de
  // MidiInputCallback
  currentMidiInput =
      juce::MidiInput::openDevice(midiInputs[index].identifier, this);

  if (currentMidiInput == nullptr) {
    std::cerr << "Erro: Nao foi possivel abrir a porta MIDI." << std::endl;
    return false;
  }

  // CRUCIAL: Inicia a thread em background que vai ficar escutando as teclas
  currentMidiInput->start();

  std::cout << "Sucesso! Escutando o dispositivo: " << midiInputs[index].name
            << std::endl;
  return true;
}

void MidiManager::handleIncomingMidiMessage(juce::MidiInput *source,
                                            const juce::MidiMessage &message) {
  if (collectorToFeed != nullptr) {
    collectorToFeed->addMessageToQueue(message);
  }
}

void MidiManager::setCollector(juce::MidiMessageCollector *collector) {
  if (collector == nullptr)
    return;
  this->collectorToFeed = collector;
}
