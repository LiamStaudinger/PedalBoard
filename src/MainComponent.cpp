#include "MainComponent.h"

MainComponent::MainComponent()
{
    addAndMakeVisible(openButton);
    addAndMakeVisible(playButton);
    addAndMakeVisible(stopButton);
    addAndMakeVisible(gainSlider);
    addAndMakeVisible(gainLabel);
    addAndMakeVisible(statusLabel);

    auto pedal = std::make_unique<GainPedal>();
    gainPedalPtr = pedal.get();
    engine.getChain().addPedal(std::move(pedal));

    gainSlider.setRange(0.0, 2.0, 0.01);
    gainSlider.setValue(1.0, juce::dontSendNotification);
    gainSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    gainSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 20);
    gainSlider.onValueChange = [this]
    {
        if (gainPedalPtr != nullptr)
            gainPedalPtr->setGain((float)gainSlider.getValue());
    };

    gainLabel.attachToComponent(&gainSlider, true);
    statusLabel.setText("No file loaded", juce::dontSendNotification);
    statusLabel.setJustificationType(juce::Justification::centredLeft);

    openButton.onClick = [this] { chooseFile(); };
    playButton.onClick = [this] { engine.play();  updateButtons(); };
    stopButton.onClick = [this] { engine.stop();  updateButtons(); };

    updateButtons();
    startTimerHz(10);

    setSize(800, 400);
}

MainComponent::~MainComponent()
{
    stopTimer();
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced(20);

    openButton.setBounds(area.removeFromTop(36));
    area.removeFromTop(12);

    auto transportRow = area.removeFromTop(36);
    playButton.setBounds(transportRow.removeFromLeft(120));
    transportRow.removeFromLeft(8);
    stopButton.setBounds(transportRow.removeFromLeft(120));
    area.removeFromTop(20);

    auto gainRow = area.removeFromTop(36);
    gainRow.removeFromLeft(50);
    gainSlider.setBounds(gainRow);
    area.removeFromTop(20);

    statusLabel.setBounds(area.removeFromTop(24));
}

void MainComponent::chooseFile()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Choose an audio file",
        juce::File::getSpecialLocation(juce::File::userMusicDirectory),
        "*.wav;*.mp3;*.aif;*.aiff;*.flac;*.ogg");

    auto flags = juce::FileBrowserComponent::openMode
               | juce::FileBrowserComponent::canSelectFiles;

    fileChooser->launchAsync(flags, [this](const juce::FileChooser& fc)
    {
        auto file = fc.getResult();
        if (file == juce::File{}) return;

        if (engine.loadFile(file))
            statusLabel.setText("Loaded: " + file.getFileName(),
                                juce::dontSendNotification);
        else
            statusLabel.setText("Failed to load: " + file.getFileName(),
                                juce::dontSendNotification);
        updateButtons();
    });
}

void MainComponent::timerCallback()
{
    updateButtons();
}

void MainComponent::updateButtons()
{
    const bool hasFile = engine.hasFile();
    const bool playing = engine.isPlaying();
    playButton.setEnabled(hasFile && ! playing);
    stopButton.setEnabled(playing);
}
