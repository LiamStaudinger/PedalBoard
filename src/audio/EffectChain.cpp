#include "audio/EffectChain.h"

void EffectChain::addPedal(std::unique_ptr<Pedal> pedal)
{
    pedals.push_back(std::move(pedal));
}

void EffectChain::clear()
{
    pedals.clear();
}

void EffectChain::prepare(const juce::dsp::ProcessSpec& spec)
{
    for (auto& p : pedals)
        p->prepare(spec);
}

void EffectChain::process(juce::dsp::AudioBlock<float>& block)
{
    for (auto& p : pedals)
        p->process(block);
}

void EffectChain::reset()
{
    for (auto& p : pedals)
        p->reset();
}
