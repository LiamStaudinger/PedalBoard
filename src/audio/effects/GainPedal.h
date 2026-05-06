#pragma once

#include <atomic>
#include "audio/Pedal.h"

class GainPedal : public Pedal
{
public:
    void prepare(const juce::dsp::ProcessSpec&) override {}
    void reset() override {}
    juce::String getName() const override { return "Gain"; }

    void process(juce::dsp::AudioBlock<float>& block) override;

    void setGain(float newGain) { gain.store(newGain, std::memory_order_relaxed); }
    float getGain() const       { return gain.load(std::memory_order_relaxed); }

private:
    std::atomic<float> gain { 1.0f };
};
