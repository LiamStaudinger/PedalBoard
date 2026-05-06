#include "audio/AudioEngine.h"

AudioEngine::AudioEngine()
{
    formatManager.registerBasicFormats();
    deviceManager.initialiseWithDefaultDevices(0, 2);

    chainedSource = std::make_unique<ChainedAudioSource>(transport, chain);
    sourcePlayer.setSource(chainedSource.get());
    deviceManager.addAudioCallback(&sourcePlayer);
}

AudioEngine::~AudioEngine()
{
    transport.setSource(nullptr);
    sourcePlayer.setSource(nullptr);
    deviceManager.removeAudioCallback(&sourcePlayer);
}

bool AudioEngine::loadFile(const juce::File& file)
{
    transport.stop();
    transport.setSource(nullptr);
    readerSource.reset();

    auto* reader = formatManager.createReaderFor(file);
    if (reader == nullptr)
        return false;

    readerSource = std::make_unique<juce::AudioFormatReaderSource>(reader, true);
    transport.setSource(readerSource.get(),
                        0,
                        nullptr,
                        reader->sampleRate);
    transport.setPosition(0.0);
    return true;
}

void AudioEngine::play()
{
    if (readerSource != nullptr)
    {
        if (transport.getCurrentPosition() >= transport.getLengthInSeconds())
            transport.setPosition(0.0);
        transport.start();
    }
}

void AudioEngine::stop()
{
    transport.stop();
}

bool AudioEngine::isPlaying() const
{
    return transport.isPlaying();
}
