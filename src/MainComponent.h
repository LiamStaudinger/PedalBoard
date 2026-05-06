#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "audio/AudioEngine.h"
#include "audio/effects/GainPedal.h"

class MainComponent : public juce::Component, private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void chooseFile();
    void timerCallback() override;
    void updateButtons();

    AudioEngine engine;
    GainPedal* gainPedalPtr { nullptr };

    juce::TextButton openButton  { "Load file..." };
    juce::TextButton playButton  { "Play" };
    juce::TextButton stopButton  { "Stop" };
    juce::Slider     gainSlider;
    juce::Label      gainLabel   { {}, "Gain" };
    juce::Label      statusLabel;

    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
