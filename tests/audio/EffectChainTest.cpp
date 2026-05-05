#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "audio/EffectChain.h"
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

TEST_CASE("Empty EffectChain is passthrough", "[EffectChain]")
{
    EffectChain chain;
    auto buffer = makeBuffer({0.5f, -0.25f, 1.0f, 0.0f});
    juce::dsp::AudioBlock<float> block(buffer);

    chain.process(block);

    CHECK_THAT(buffer.getSample(0, 0), WithinAbs(0.5f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 1), WithinAbs(-0.25f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 2), WithinAbs(1.0f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 3), WithinAbs(0.0f, 1e-6f));
}

TEST_CASE("EffectChain with one GainPedal applies its gain", "[EffectChain]")
{
    EffectChain chain;
    auto pedal = std::make_unique<GainPedal>();
    pedal->setGain(0.5f);
    chain.addPedal(std::move(pedal));

    auto buffer = makeBuffer({1.0f, -1.0f, 0.4f, 0.0f});
    juce::dsp::AudioBlock<float> block(buffer);

    chain.process(block);

    CHECK_THAT(buffer.getSample(0, 0), WithinAbs(0.5f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 1), WithinAbs(-0.5f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 2), WithinAbs(0.2f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 3), WithinAbs(0.0f, 1e-6f));
}

TEST_CASE("EffectChain applies pedals in order (gains compose multiplicatively)",
          "[EffectChain]")
{
    EffectChain chain;
    auto a = std::make_unique<GainPedal>(); a->setGain(0.5f);
    auto b = std::make_unique<GainPedal>(); b->setGain(0.25f);
    chain.addPedal(std::move(a));
    chain.addPedal(std::move(b));

    auto buffer = makeBuffer({1.0f, -1.0f});
    juce::dsp::AudioBlock<float> block(buffer);

    chain.process(block);

    CHECK_THAT(buffer.getSample(0, 0), WithinAbs(0.125f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 1), WithinAbs(-0.125f, 1e-6f));
}

TEST_CASE("EffectChain::clear removes all pedals", "[EffectChain]")
{
    EffectChain chain;
    chain.addPedal(std::make_unique<GainPedal>());
    chain.addPedal(std::make_unique<GainPedal>());
    REQUIRE(chain.size() == 2);

    chain.clear();
    REQUIRE(chain.size() == 0);
}

TEST_CASE("EffectChain::prepare and reset work on a populated chain", "[EffectChain]")
{
    EffectChain chain;
    chain.addPedal(std::make_unique<GainPedal>());
    chain.addPedal(std::make_unique<GainPedal>());

    juce::dsp::ProcessSpec spec { 44100.0, 512, 2 };
    chain.prepare(spec);
    chain.reset();
    SUCCEED();
}
