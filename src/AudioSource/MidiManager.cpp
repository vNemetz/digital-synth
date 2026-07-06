#include "MidiManager.hpp"

#include <chrono>
#include <iostream>

MidiManager::MidiManager(juce::MidiMessageCollector *collector) {
  setCollector(collector);
}

MidiManager::~MidiManager() { stop(); }

void MidiManager::start() {
  if (running.exchange(true))
    return;                       // já rodando
  pollThread = std::thread(&MidiManager::pollLoop, this);
}

void MidiManager::stop() {
  if (!running.exchange(false))
    return;                       // já parado
  if (pollThread.joinable())
    pollThread.join();
  if (currentMidiInput != nullptr) {
    currentMidiInput->stop();
    currentMidiInput.reset();
  }
  openedIdentifier = juce::String();
}

bool MidiManager::isRealDevice(const juce::MidiDeviceInfo &d) {
  // "Midi Through" é uma porta virtual do ALSA (snd-seq-dummy) que existe
  // sempre e nunca entrega as teclas — abrir ela dá "sucesso" mas sem som.
  return !d.name.containsIgnoreCase("Through");
}

bool MidiManager::tryOpenBestDevice() {
  for (const auto &info : juce::MidiInput::getAvailableDevices()) {
    if (!isRealDevice(info))
      continue;

    auto input = juce::MidiInput::openDevice(info.identifier, this);
    if (input == nullptr)
      continue;

    input->start();
    currentMidiInput = std::move(input);
    openedIdentifier = info.identifier;
    std::cout << "MIDI: escutando \"" << info.name << "\"" << std::endl;
    return true;
  }
  return false;
}

void MidiManager::pollLoop() {
  using namespace std::chrono_literals;
  bool warnedWaiting = false;

  while (running) {
    // 1. Já temos um dispositivo aberto? Confirma que ele ainda está plugado.
    if (currentMidiInput != nullptr) {
      bool stillThere = false;
      for (const auto &d : juce::MidiInput::getAvailableDevices())
        if (d.identifier == openedIdentifier) {
          stillThere = true;
          break;
        }

      if (!stillThere) {
        std::cout << "MIDI: dispositivo removido; procurando de novo…"
                  << std::endl;
        currentMidiInput->stop();
        currentMidiInput.reset();
        openedIdentifier = juce::String();
      }
    }

    // 2. Sem dispositivo? Tenta abrir o primeiro teclado real que aparecer.
    if (currentMidiInput == nullptr) {
      if (tryOpenBestDevice()) {
        warnedWaiting = false;
      } else if (!warnedWaiting) {
        std::cout << "MIDI: nenhum teclado ainda (só 'Through'); aguardando…"
                  << std::endl;
        warnedWaiting = true;      // avisa uma vez, não polui o journal
      }
    }

    // Dorme ~1s em passos curtos pra encerrar rápido quando running=false.
    for (int i = 0; i < 10 && running; ++i)
      std::this_thread::sleep_for(100ms);
  }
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
