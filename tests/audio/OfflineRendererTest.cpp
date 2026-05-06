#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <juce_audio_formats/juce_audio_formats.h>
#include "audio/OfflineRenderer.h"
#include "audio/EffectChain.h"
#include "audio/effects/GainPedal.h"

using Catch::Matchers::WithinAbs;

namespace
{
    juce::File writeSineWav(float frequencyHz = 440.0f, float amplitude = 0.5f)
    {
        const double sampleRate = 44100.0;
        const int numSamples = static_cast<int>(sampleRate);
        const int numChannels = 2;

        juce::AudioBuffer<float> buffer(numChannels, numSamples);
        for (int i = 0; i < numSamples; ++i)
        {
            const float v = amplitude
                * std::sin(2.0f * juce::MathConstants<float>::pi
                           * frequencyHz * (float)i / (float)sampleRate);
            buffer.setSample(0, i, v);
            buffer.setSample(1, i, v);
        }

        auto file = juce::File::createTempFile(".wav");
        juce::WavAudioFormat fmt;
        std::unique_ptr<juce::FileOutputStream> stream(file.createOutputStream());
        REQUIRE(stream != nullptr);
        std::unique_ptr<juce::AudioFormatWriter> writer(
            fmt.createWriterFor(stream.get(), sampleRate, numChannels, 16, {}, 0));
        REQUIRE(writer != nullptr);
        stream.release();
        writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
        return file;
    }

    juce::AudioBuffer<float> readWav(const juce::File& file)
    {
        juce::AudioFormatManager mgr;
        mgr.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader(mgr.createReaderFor(file));
        REQUIRE(reader != nullptr);
        juce::AudioBuffer<float> buffer((int)reader->numChannels,
                                        (int)reader->lengthInSamples);
        reader->read(&buffer, 0, (int)reader->lengthInSamples, 0, true, true);
        return buffer;
    }
}

TEST_CASE("OfflineRenderer with empty chain produces identical output", "[OfflineRenderer]")
{
    auto in = writeSineWav();
    auto out = juce::File::createTempFile(".wav");

    EffectChain chain;
    REQUIRE(petalboard::renderFileOffline(in, out, chain));

    auto inBuf = readWav(in);
    auto outBuf = readWav(out);

    REQUIRE(outBuf.getNumChannels() == inBuf.getNumChannels());
    REQUIRE(outBuf.getNumSamples() == inBuf.getNumSamples());

    for (int ch = 0; ch < inBuf.getNumChannels(); ++ch)
        for (int i : {0, 100, 1000, 10000, inBuf.getNumSamples() - 1})
            CHECK_THAT(outBuf.getSample(ch, i),
                       WithinAbs(inBuf.getSample(ch, i), 1.0f / 32767.0f));

    in.deleteFile();
    out.deleteFile();
}

TEST_CASE("OfflineRenderer with GainPedal(0.5) halves output amplitude",
          "[OfflineRenderer]")
{
    auto in = writeSineWav(440.0f, 0.8f);
    auto out = juce::File::createTempFile(".wav");

    EffectChain chain;
    auto gain = std::make_unique<GainPedal>();
    gain->setGain(0.5f);
    chain.addPedal(std::move(gain));

    REQUIRE(petalboard::renderFileOffline(in, out, chain));

    auto outBuf = readWav(out);

    float maxAbs = 0.0f;
    for (int ch = 0; ch < outBuf.getNumChannels(); ++ch)
        for (int i = 0; i < outBuf.getNumSamples(); ++i)
            maxAbs = std::max(maxAbs, std::abs(outBuf.getSample(ch, i)));

    CHECK_THAT(maxAbs, WithinAbs(0.4f, 0.01f));

    in.deleteFile();
    out.deleteFile();
}

TEST_CASE("OfflineRenderer fails gracefully on non-existent input", "[OfflineRenderer]")
{
    juce::File missing("/tmp/petalboard_definitely_does_not_exist_xyz.wav");
    auto out = juce::File::createTempFile(".wav");

    EffectChain chain;
    REQUIRE_FALSE(petalboard::renderFileOffline(missing, out, chain));

    out.deleteFile();
}
