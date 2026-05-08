#include "audio/effects/DistortionPedal.h"
#include <cmath>

void DistortionPedal::process(juce::dsp::AudioBlock<float>& block)
{
    const float d = drive.load(std::memory_order_relaxed);
    for (size_t ch = 0; ch < block.getNumChannels(); ++ch) {
        auto* samples = block.getChannelPointer(ch);
        for (size_t i = 0; i < block.getNumSamples(); ++i) {
            samples[i] = tanh(d * samples[i]);
        }

    }

}
