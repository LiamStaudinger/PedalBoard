#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include "audio/EffectChain.h"
#include "audio/ChainedAudioSource.h"

class AudioEngine
{
public:
    AudioEngine();
    ~AudioEngine();

    bool loadFile(const juce::File& file);

    void play();
    void stop();
    bool isPlaying() const;
    bool hasFile() const { return readerSource != nullptr; }

    EffectChain& getChain() { return chain; }

    juce::AudioDeviceManager& getDeviceManager() { return deviceManager; }

private:
    juce::AudioFormatManager formatManager;
    juce::AudioDeviceManager  deviceManager;
    juce::AudioTransportSource transport;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;

    EffectChain chain;
    std::unique_ptr<ChainedAudioSource> chainedSource;
    juce::AudioSourcePlayer sourcePlayer;
};
