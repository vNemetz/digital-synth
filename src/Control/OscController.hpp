#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <juce_osc/juce_osc.h>

#include "AudioSource/SynthAudioSource.hpp"

class HardwareController;  // notifica o LCD/estado físico (forward decl)

class OscController : private juce::OSCReceiver,
                      private juce::OSCReceiver::Listener<juce::OSCReceiver::RealtimeCallback> {
private:
  struct EnvelopeParams {
    float attackMs = 50.0f;
    float decayMs = 200.0f;
    float sustain = 0.65f;
    float releaseMs = 400.0f;
  };

  struct FilterParams {
    FilterMode mode = FilterMode::LowPass;
    float cutoff = 1200.0f;
    float resonance = 0.3f;
    float envDepth = 5000.0f;
    EnvelopeParams envelope { 100.0f, 500.0f, 0.1f, 1000.0f };
  };

  SynthAudioSource& synth;
  juce::MidiMessageCollector& midiCollector;
  juce::OSCSender sender;

  // Notificado quando um parâmetro chega do backend, para o LCD refletir.
  HardwareController* hardware = nullptr;

  EnvelopeParams ampEnvelope;
  FilterParams filter;

  int listenPort = 57120;
  juce::String backendHost;
  int backendPort = 57121;
  bool senderConnected = false;

  void oscMessageReceived(const juce::OSCMessage& message) override;

  static int getEnvInt(const char* name, int fallback);
  static juce::String getEnvString(const char* name, const juce::String& fallback);
  static bool getFloatArg(const juce::OSCMessage& message, float& value);
  static bool getIntArg(const juce::OSCMessage& message, int& value);
  static bool getStringArg(const juce::OSCMessage& message, juce::String& value);
  static float msToSeconds(float valueMs);
  static WaveformType parseWaveform(const juce::String& value);
  static FilterMode parseFilterMode(const juce::String& value);

  void applyAmpEnvelope();
  void applyFilter();
  void handleAddress(const juce::String& address, const juce::OSCMessage& message);

public:
  OscController(SynthAudioSource& synthEngine, juce::MidiMessageCollector& collector);
  ~OscController();

  bool start();
  void stop();
  void sendStateJson(const juce::String& json);

  // Liga o canal de notificação para o HardwareController (LCD/estado físico).
  void setHardwareController(HardwareController* hw) { hardware = hw; }
};
