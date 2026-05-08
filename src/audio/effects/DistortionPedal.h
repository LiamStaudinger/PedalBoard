#pragma once

#include <atomic>
#include "audio/Pedal.h"

class DistortionPedal : public Pedal
{
public:
    void prepare(const juce::dsp::ProcessSpec&) override {}
    void reset() override {}
    juce::String getName() const override { return "Distortion"; }

    void process(juce::dsp::AudioBlock<float>& block) override;

    void setDrive(float newDrive) { drive.store(newDrive, std::memory_order_relaxed); }
    float getDrive() const        { return drive.load(std::memory_order_relaxed); }

private:
    std::atomic<float> drive { 1.0f };
};
