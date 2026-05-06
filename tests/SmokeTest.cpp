#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

TEST_CASE("Catch2 runs and JUCE links", "[smoke]")
{
    juce::AudioBuffer<float> buffer(2, 64);
    buffer.clear();
    REQUIRE(buffer.getNumChannels() == 2);
    REQUIRE(buffer.getNumSamples() == 64);
    REQUIRE(buffer.getSample(0, 0) == 0.0f);
}
