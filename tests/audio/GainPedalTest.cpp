#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "audio/effects/GainPedal.h"

using Catch::Matchers::WithinAbs;

namespace
{
    juce::AudioBuffer<float> makeBuffer(std::initializer_list<float> samples)
    {
        juce::AudioBuffer<float> buffer(1, (int)samples.size());
        int i = 0;
        for (float s : samples)
            buffer.setSample(0, i++, s);
        return buffer;
    }
}

TEST_CASE("GainPedal default gain is unity", "[GainPedal]")
{
    GainPedal pedal;
    auto buffer = makeBuffer({0.25f, -0.5f, 1.0f, -1.0f});
    juce::dsp::AudioBlock<float> block(buffer);

    pedal.process(block);

    CHECK_THAT(buffer.getSample(0, 0), WithinAbs(0.25f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 1), WithinAbs(-0.5f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 2), WithinAbs(1.0f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 3), WithinAbs(-1.0f, 1e-6f));
}

TEST_CASE("GainPedal scales every sample by gain", "[GainPedal]")
{
    GainPedal pedal;
    pedal.setGain(0.5f);
    auto buffer = makeBuffer({1.0f, -1.0f, 0.4f, 0.0f});
    juce::dsp::AudioBlock<float> block(buffer);

    pedal.process(block);

    CHECK_THAT(buffer.getSample(0, 0), WithinAbs(0.5f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 1), WithinAbs(-0.5f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 2), WithinAbs(0.2f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 3), WithinAbs(0.0f, 1e-6f));
}

TEST_CASE("GainPedal name is 'Gain'", "[GainPedal]")
{
    GainPedal pedal;
    REQUIRE(pedal.getName() == "Gain");
}
