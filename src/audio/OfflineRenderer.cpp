#include "audio/OfflineRenderer.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_basics/juce_audio_basics.h>

namespace petalboard
{
    bool renderFileOffline(const juce::File& input,
                           const juce::File& output,
                           EffectChain& chain)
    {
        if (! input.existsAsFile())
            return false;

        juce::AudioFormatManager mgr;
        mgr.registerBasicFormats();

        std::unique_ptr<juce::AudioFormatReader> reader(mgr.createReaderFor(input));
        if (reader == nullptr)
            return false;

        const auto sampleRate = reader->sampleRate;
        const auto numChannels = static_cast<int>(reader->numChannels);
        const auto totalSamples = static_cast<int>(reader->lengthInSamples);
        constexpr int blockSize = 512;

        juce::WavAudioFormat wav;
        if (output.exists()) output.deleteFile();
        std::unique_ptr<juce::FileOutputStream> stream(output.createOutputStream());
        if (stream == nullptr) return false;

        std::unique_ptr<juce::AudioFormatWriter> writer(
            wav.createWriterFor(stream.get(), sampleRate, (unsigned)numChannels,
                                16, {}, 0));
        if (writer == nullptr) return false;
        stream.release();

        juce::dsp::ProcessSpec spec {
            sampleRate,
            static_cast<juce::uint32>(blockSize),
            static_cast<juce::uint32>(numChannels)
        };
        chain.prepare(spec);

        juce::AudioBuffer<float> buffer(numChannels, blockSize);
        int samplesRemaining = totalSamples;
        juce::int64 readPos = 0;

        while (samplesRemaining > 0)
        {
            const int thisBlock = std::min(blockSize, samplesRemaining);
            buffer.clear();
            reader->read(&buffer, 0, thisBlock, readPos, true, true);

            juce::dsp::AudioBlock<float> block(buffer);
            auto sub = block.getSubBlock(0, static_cast<std::size_t>(thisBlock));
            chain.process(sub);

            if (! writer->writeFromAudioSampleBuffer(buffer, 0, thisBlock))
            {
                chain.reset();
                return false;
            }

            readPos += thisBlock;
            samplesRemaining -= thisBlock;
        }

        chain.reset();
        return true;
    }
}
