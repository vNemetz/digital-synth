cmake_minimum_required(VERSION 3.15)
project(DigitalSynth VERSION 1.0.0)

add_subdirectory(JUCE)

juce_add_console_app(DigitalSynth PRODUCT_NAME "DigitalSynth")

target_sources(DigitalSynth PRIVATE
    src/Main.cpp
    src/AudioSource/MidiManager.cpp
    src/AudioSource/SynthAudioSource.cpp
    src/AudioSource/Voice.cpp
    src/AudioManipulation/AdsrEnvelope.cpp
    src/Hardware/LcdI2C.cpp
    src/Hardware/HardwareController.cpp
)

target_link_libraries(DigitalSynth PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_processors
    juce::juce_core
    juce::juce_events
)

# Hardware físico — só linka quando compilando para o RPi
if(DEFINED HARDWARE_ENABLED)
    target_compile_definitions(DigitalSynth PRIVATE HARDWARE_ENABLED=1)
    find_library(PIGPIO_LIB pigpio REQUIRED)
    target_link_libraries(DigitalSynth PRIVATE ${PIGPIO_LIB} i2c pthread)
endif()

target_include_directories(DigitalSynth PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(DigitalSynth PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_ALSA=1
    JUCE_PULSEAUDIO=0
    JUCE_USE_X11=0
    JUCE_USE_WAYLAND=0
)
