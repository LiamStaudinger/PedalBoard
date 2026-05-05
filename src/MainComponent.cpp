#include "MainComponent.h"

MainComponent::MainComponent()
{
    setSize(800, 400);
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);
    g.setColour(juce::Colours::white);
    g.setFont(20.0f);
    g.drawText("PetalBoard", getLocalBounds(), juce::Justification::centred);
}

void MainComponent::resized() {}
