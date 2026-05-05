#pragma once

#include <memory>
#include <vector>
#include "audio/Pedal.h"

class EffectChain
{
public:
    void addPedal(std::unique_ptr<Pedal> pedal);
    void clear();
    std::size_t size() const { return pedals.size(); }

    void prepare(const juce::dsp::ProcessSpec& spec);
    void process(juce::dsp::AudioBlock<float>& block);
    void reset();

private:
    std::vector<std::unique_ptr<Pedal>> pedals;
};
