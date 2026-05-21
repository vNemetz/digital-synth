#include "MidiManager.hpp"

MidiManager::MidiManager(juce::MidiMessageCollector* collector)
{
  setCollector(collector);
}

MidiManager::~MidiManager() {}

bool MidiManager::openDevice(int index)
{
}

void MidiManager::handleIncomingMidiMessage(juce::MidiInput *source,
                                            const juce::MidiMessage &message)
{
  if (collectorToFeed != nullptr)
  {
    collectorToFeed->addMessageToQueue(message);
  }
}

void MidiManager::setCollector(juce::MidiMessageCollector* collector){
  if(collector == nullptr) return;
  this->collectorToFeed = collector;
}