#include "MainComponent.h"

MainComponent::MainComponent()
{
    addAndMakeVisible(openButton);
    addAndMakeVisible(playButton);
    addAndMakeVisible(stopButton);
    addAndMakeVisible(driveSlider);
    addAndMakeVisible(driveLabel);
    addAndMakeVisible(gainSlider);
    addAndMakeVisible(gainLabel);
    addAndMakeVisible(statusLabel);

    auto distortion = std::make_unique<DistortionPedal>();
    distortionPedalPtr = distortion.get();
    engine.getChain().addPedal(std::move(distortion));

    auto gain = std::make_unique<GainPedal>();
    gainPedalPtr = gain.get();
    engine.getChain().addPedal(std::move(gain));

    driveSlider.setRange(1.0, 20.0, 0.1);
    driveSlider.setValue(1.0, juce::dontSendNotification);
    driveSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    driveSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 20);
    driveSlider.onValueChange = [this]
    {
        if (distortionPedalPtr != nullptr)
            distortionPedalPtr->setDrive((float)driveSlider.getValue());
    };

    gainSlider.setRange(0.0, 2.0, 0.01);
    gainSlider.setValue(1.0, juce::dontSendNotification);
    gainSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    gainSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 20);
    gainSlider.onValueChange = [this]
    {
        if (gainPedalPtr != nullptr)
            gainPedalPtr->setGain((float)gainSlider.getValue());
    };

    driveLabel.attachToComponent(&driveSlider, true);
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

    auto driveRow = area.removeFromTop(36);
    driveRow.removeFromLeft(50);
    driveSlider.setBounds(driveRow);
    area.removeFromTop(8);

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
