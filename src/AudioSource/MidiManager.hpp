#pragma once
#include <juce_audio_devices/juce_audio_devices.h>

class MidiManager : public juce::MidiInputCallback {
private:
  std::unique_ptr<juce::MidiInput> currentMidiInput;
  juce::MidiMessageCollector *collectorToFeed = nullptr;

public:
  // Construtor e Destrutor padrão
  MidiManager(juce::MidiMessageCollector* collector);
  ~MidiManager();

  bool openDevice(int index);

  void setCollector(juce::MidiMessageCollector* collector);

  void handleIncomingMidiMessage(juce::MidiInput *source,
                                 const juce::MidiMessage &message) override;
};
