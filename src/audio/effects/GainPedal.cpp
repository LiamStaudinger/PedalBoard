#include "audio/effects/GainPedal.h"

void GainPedal::process(juce::dsp::AudioBlock<float>& block)
{
    block.multiplyBy(gain.load(std::memory_order_relaxed));
}
