#include "audio/effects/DistortionPedal.h"
#include <cmath>

void DistortionPedal::process(juce::dsp::AudioBlock<float>& block)
{
    const float d = drive.load(std::memory_order_relaxed);

    // -----------------------------------------------------------------------
    // YOUR CODE GOES HERE.
    //
    // You have:
    //   - `block` — the audio buffer to process IN PLACE
    //   - `d`     — the current Drive value (a float, e.g. 1.0 = clean,
    //                higher = more distortion)
    //
    // The iteration pattern for an AudioBlock<float> looks like:
    //
    //   for (size_t ch = 0; ch < block.getNumChannels(); ++ch)
    //   {
    //       auto* samples = block.getChannelPointer(ch);
    //       for (size_t i = 0; i < block.getNumSamples(); ++i)
    //       {
    //           float x = samples[i];
    //           // transform x here:
    //           samples[i] = /* your shaper applied to (d * x) */;
    //       }
    //   }
    //
    // Pick ONE shaper to start:
    //   - Hard clip:  std::clamp(d * x, -1.0f, 1.0f)
    //   - Soft clip:  std::tanh(d * x)
    //
    // Note: std::clamp is in <algorithm>; std::tanh is in <cmath>.
    // -----------------------------------------------------------------------
    for (size_t ch = 0; ch < block.getNumChannels(); ++ch) {
        auto* samples = block.getChannelPointer(ch);
        for (size_t i = 0; i < block.getNumSamples(); ++i) {
            samples[i] = tanh(d * samples[i]);
        }

    }

}
