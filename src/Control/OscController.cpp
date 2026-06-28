#include "Control/OscController.hpp"
#include "Hardware/HardwareController.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>

namespace {
constexpr int DEFAULT_OSC_LISTEN_PORT = 57120;
constexpr int DEFAULT_BACKEND_OSC_PORT = 57121;
constexpr float MIN_TIME_MS = 1.0f;
}

OscController::OscController(SynthAudioSource& synthEngine, juce::MidiMessageCollector& collector)
    : synth(synthEngine), midiCollector(collector) {
  listenPort = getEnvInt("SYNTH_OSC_LISTEN_PORT", DEFAULT_OSC_LISTEN_PORT);
  backendHost = getEnvString("BACKEND_OSC_HOST", "127.0.0.1");
  backendPort = getEnvInt("BACKEND_OSC_PORT", DEFAULT_BACKEND_OSC_PORT);
}

OscController::~OscController() {
  stop();
}

bool OscController::start() {
  if (!connect(listenPort)) {
    std::cerr << "Failed to bind OSC receiver on port " << listenPort << std::endl;
    return false;
  }

  addListener(this);
  senderConnected = sender.connect(backendHost, backendPort);

  std::cout << "OSC receiver listening on port " << listenPort << std::endl;
  if (senderConnected) {
    std::cout << "OSC feedback target " << backendHost.toStdString() << ":" << backendPort << std::endl;
  } else {
    std::cout << "Warning: OSC feedback target unavailable (" << backendHost.toStdString() << ":" << backendPort << ")" << std::endl;
  }

  return true;
}

void OscController::stop() {
  removeListener(this);
  disconnect();
  sender.disconnect();
  senderConnected = false;
}

void OscController::sendStateJson(const juce::String& json) {
  if (senderConnected) {
    sender.send("/synth/state", json);
  }
}

void OscController::oscMessageReceived(const juce::OSCMessage& message) {
  const auto address = message.getAddressPattern().toString();
  std::cout << "OSC <- " << address.toStdString() << " (" << message.size() << " arg(s))" << std::endl;
  handleAddress(address, message);
}

void OscController::handleAddress(const juce::String& address, const juce::OSCMessage& message) {
  int intValue = 0;
  float floatValue = 0.0f;
  juce::String stringValue;

  if (address == "/synth/note/on" && getIntArg(message, intValue)) {
    midiCollector.addMessageToQueue(juce::MidiMessage::noteOn(1, intValue, 1.0f));
    return;
  }

  if (address == "/synth/note/off" && getIntArg(message, intValue)) {
    midiCollector.addMessageToQueue(juce::MidiMessage::noteOff(1, intValue));
    return;
  }

  if (address == "/synth/volume" && getFloatArg(message, floatValue)) {
    synth.setMasterVolume(floatValue);
    if (hardware) hardware->remoteSetVolume(floatValue);
    return;
  }

  if (address == "/synth/waveform" && getStringArg(message, stringValue)) {
    const auto waveform = parseWaveform(stringValue);
    synth.setOscillatorsWaveforms(waveform, waveform);
    if (hardware) hardware->remoteSetWaveform(waveform);
    return;
  }

  if (address == "/synth/adsr/attack" && getFloatArg(message, floatValue)) {
    ampEnvelope.attackMs = std::max(floatValue, MIN_TIME_MS);
    applyAmpEnvelope();
    if (hardware) hardware->remoteSetAttack(msToSeconds(ampEnvelope.attackMs));
    return;
  }

  if (address == "/synth/adsr/decay" && getFloatArg(message, floatValue)) {
    ampEnvelope.decayMs = std::max(floatValue, MIN_TIME_MS);
    applyAmpEnvelope();
    if (hardware) hardware->remoteSetDecay(msToSeconds(ampEnvelope.decayMs));
    return;
  }

  if (address == "/synth/adsr/sustain" && getFloatArg(message, floatValue)) {
    ampEnvelope.sustain = std::clamp(floatValue, 0.0f, 1.0f);
    applyAmpEnvelope();
    if (hardware) hardware->remoteSetSustain(ampEnvelope.sustain);
    return;
  }

  if (address == "/synth/adsr/release" && getFloatArg(message, floatValue)) {
    ampEnvelope.releaseMs = std::max(floatValue, MIN_TIME_MS);
    applyAmpEnvelope();
    if (hardware) hardware->remoteSetRelease(msToSeconds(ampEnvelope.releaseMs));
    return;
  }

  if (address == "/synth/filter/type" && getStringArg(message, stringValue)) {
    filter.mode = parseFilterMode(stringValue);
    applyFilter();
    return;
  }

  if (address == "/synth/filter/cutoff" && getFloatArg(message, floatValue)) {
    filter.cutoff = std::clamp(floatValue, 20.0f, 20000.0f);
    applyFilter();
    return;
  }

  if (address == "/synth/filter/res" && getFloatArg(message, floatValue)) {
    filter.resonance = std::clamp(floatValue, 0.0f, 0.99f);
    applyFilter();
    return;
  }

  if (address == "/synth/filter/envDepth" && getFloatArg(message, floatValue)) {
    filter.envDepth = std::max(floatValue, 0.0f);
    applyFilter();
    return;
  }

  if (address == "/synth/filter/adsr/attack" && getFloatArg(message, floatValue)) {
    filter.envelope.attackMs = std::max(floatValue, MIN_TIME_MS);
    applyFilter();
    return;
  }

  if (address == "/synth/filter/adsr/decay" && getFloatArg(message, floatValue)) {
    filter.envelope.decayMs = std::max(floatValue, MIN_TIME_MS);
    applyFilter();
    return;
  }

  if (address == "/synth/filter/adsr/sustain" && getFloatArg(message, floatValue)) {
    filter.envelope.sustain = std::clamp(floatValue, 0.0f, 1.0f);
    applyFilter();
    return;
  }

  if (address == "/synth/filter/adsr/release" && getFloatArg(message, floatValue)) {
    filter.envelope.releaseMs = std::max(floatValue, MIN_TIME_MS);
    applyFilter();
    return;
  }

  std::cout << "Unhandled OSC message: " << address.toStdString() << std::endl;
}

int OscController::getEnvInt(const char* name, int fallback) {
  const char* raw = std::getenv(name);
  if (raw == nullptr) return fallback;

  const int parsed = std::atoi(raw);
  return parsed > 0 && parsed <= 65535 ? parsed : fallback;
}

juce::String OscController::getEnvString(const char* name, const juce::String& fallback) {
  const char* raw = std::getenv(name);
  return raw == nullptr || raw[0] == '\0' ? fallback : juce::String(raw);
}

bool OscController::getFloatArg(const juce::OSCMessage& message, float& value) {
  if (message.size() < 1) return false;

  const auto& arg = message[0];
  if (arg.isFloat32()) {
    value = arg.getFloat32();
    return true;
  }

  if (arg.isInt32()) {
    value = (float)arg.getInt32();
    return true;
  }

  return false;
}

bool OscController::getIntArg(const juce::OSCMessage& message, int& value) {
  if (message.size() < 1) return false;

  const auto& arg = message[0];
  if (arg.isInt32()) {
    value = arg.getInt32();
    return true;
  }

  if (arg.isFloat32()) {
    value = (int)arg.getFloat32();
    return true;
  }

  return false;
}

bool OscController::getStringArg(const juce::OSCMessage& message, juce::String& value) {
  if (message.size() < 1) return false;

  const auto& arg = message[0];
  if (!arg.isString()) return false;

  value = arg.getString();
  return true;
}

float OscController::msToSeconds(float valueMs) {
  return std::max(valueMs, MIN_TIME_MS) / 1000.0f;
}

WaveformType OscController::parseWaveform(const juce::String& value) {
  if (value.equalsIgnoreCase("square")) return WaveformType::Square;
  if (value.equalsIgnoreCase("sawtooth")) return WaveformType::Sawtooth;
  if (value.equalsIgnoreCase("triangle")) return WaveformType::Triangle;
  return WaveformType::Sine;
}

FilterMode OscController::parseFilterMode(const juce::String& value) {
  return value.equalsIgnoreCase("none") ? FilterMode::None : FilterMode::LowPass;
}

void OscController::applyAmpEnvelope() {
  synth.setAmplitudeEnvParams(
    msToSeconds(ampEnvelope.attackMs),
    msToSeconds(ampEnvelope.decayMs),
    ampEnvelope.sustain,
    msToSeconds(ampEnvelope.releaseMs)
  );
}

void OscController::applyFilter() {
  synth.setFilterMode(filter.mode);
  synth.setLpfParams(filter.cutoff, filter.envDepth, filter.resonance);
  synth.setFilterEnvParams(
    msToSeconds(filter.envelope.attackMs),
    msToSeconds(filter.envelope.decayMs),
    filter.envelope.sustain,
    msToSeconds(filter.envelope.releaseMs)
  );
}
