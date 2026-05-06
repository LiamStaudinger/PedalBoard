#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "audio/EffectChain.h"

class ChainedAudioSource : public juce::AudioSource
{
public:
    ChainedAudioSource(juce::AudioSource& sourceToUse, EffectChain& chainToUse);

    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void releaseResources() override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info) override;

private:
    juce::AudioSource& source;
    EffectChain& chain;
    int blockSize { 0 };
    double currentSampleRate { 0.0 };
};
