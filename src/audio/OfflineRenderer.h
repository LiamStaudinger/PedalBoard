#pragma once

#include <juce_core/juce_core.h>
#include "audio/EffectChain.h"

namespace petalboard
{
    bool renderFileOffline(const juce::File& input,
                           const juce::File& output,
                           EffectChain& chain);
}
