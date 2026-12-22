#include "PluginProcessor.h"
#include "PluginEditor.h"

VocalSynthAudioProcessorEditor::VocalSynthAudioProcessorEditor (VocalSynthAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    loadVocalButton.onClick = [this] { openVocalFileChooser(); };
    addAndMakeVisible (loadVocalButton);

    statusLabel.setText ("No vocal sample loaded", juce::dontSendNotification);
    statusLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (statusLabel);

    pianoRoll.setSize (1600, 37 * 22);
    pianoRollViewport.setViewedComponent (&pianoRoll, false);
    pianoRollViewport.setScrollBarsShown (true, true);
    addAndMakeVisible (pianoRollViewport);

    setSize (900, 560);
}

VocalSynthAudioProcessorEditor::~VocalSynthAudioProcessorEditor()
{
}

void VocalSynthAudioProcessorEditor::openVocalFileChooser()
{
    fileChooser = std::make_unique<juce::FileChooser> (
        "Select Vocal Reference Sample (.wav)",
        juce::File{},
        "*.wav;*.mp3;*.flac"
    );

    auto chooserFlags = juce::FileBrowserComponent::openMode
                      | juce::FileBrowserComponent::canSelectFiles;

    fileChooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& fc)
    {
        auto file = fc.getResult();
        if (file.existsAsFile())
        {
            audioProcessor.loadedVocalSampleFile = file;
            statusLabel.setText ("Loaded: " + file.getFileName(), juce::dontSendNotification);
        }
    });
}

void VocalSynthAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff16161b));

    g.setColour (juce::Colours::white);
    g.setFont (18.0f);
    g.drawText ("VocalSynthVST - Phase 1 (Piano Roll + Lyrics)", 16, 10, 420, 30, juce::Justification::centredLeft);
}

void VocalSynthAudioProcessorEditor::resized()
{
    loadVocalButton.setBounds (getWidth() - 220, 12, 204, 28);
    statusLabel.setBounds (16, 42, getWidth() - 32, 22);
    pianoRollViewport.setBounds (16, 72, getWidth() - 32, getHeight() - 88);
}
