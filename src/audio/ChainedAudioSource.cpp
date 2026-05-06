#include "audio/ChainedAudioSource.h"

ChainedAudioSource::ChainedAudioSource(juce::AudioSource& sourceToUse,
                                       EffectChain& chainToUse)
    : source(sourceToUse), chain(chainToUse) {}

void ChainedAudioSource::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    blockSize = samplesPerBlockExpected;
    currentSampleRate = sampleRate;
    source.prepareToPlay(samplesPerBlockExpected, sampleRate);

    juce::dsp::ProcessSpec spec {
        sampleRate,
        static_cast<juce::uint32>(samplesPerBlockExpected),
        2
    };
    chain.prepare(spec);
}

void ChainedAudioSource::releaseResources()
{
    source.releaseResources();
    chain.reset();
}

void ChainedAudioSource::getNextAudioBlock(const juce::AudioSourceChannelInfo& info)
{
    source.getNextAudioBlock(info);

    juce::dsp::AudioBlock<float> block(*info.buffer);
    auto sub = block.getSubBlock(static_cast<std::size_t>(info.startSample),
                                 static_cast<std::size_t>(info.numSamples));
    chain.process(sub);
}
