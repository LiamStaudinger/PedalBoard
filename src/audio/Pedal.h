#pragma once

#include <juce_dsp/juce_dsp.h>

class Pedal
{
public:
    virtual ~Pedal() = default;

    virtual void prepare(const juce::dsp::ProcessSpec& spec) = 0;

    virtual void process(juce::dsp::AudioBlock<float>& block) = 0;

    virtual void reset() = 0;

    virtual juce::String getName() const = 0;
};
