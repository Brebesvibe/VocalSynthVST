#include "PluginProcessor.h"
#include "PluginEditor.h"

VocalSynthAudioProcessorEditor::VocalSynthAudioProcessorEditor (VocalSynthAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (820, 480);

    // Judul UI
    titleLabel.setText ("VocalSynthVST - Phase 3 (Live Sync + Piano Keys)", juce::dontSendNotification);
    titleLabel.setFont (juce::Font (18.0f, juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (titleLabel);

    // Info status sampel vokal
    sampleStatusLabel.setText (
        audioProcessor.loadedVocalSampleFile.existsAsFile()
            ? "Loaded: " + audioProcessor.loadedVocalSampleFile.getFileName()
            : "No vocal sample loaded",
        juce::dontSendNotification
    );
    sampleStatusLabel.setFont (juce::Font (13.0f));
    sampleStatusLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (sampleStatusLabel);

    // Tombol load vocal sample (.wav)
    loadSampleButton.setButtonText ("Load Vocal Sample (.wav)");
    loadSampleButton.onClick = [this]()
    {
        fileChooser = std::make_unique<juce::FileChooser> (
            "Select a Vocal Sample (.wav)",
            juce::File {},
            "*.wav"
        );

        auto chooserFlags = juce::FileBrowserComponent::openMode
                          | juce::FileBrowserComponent::canSelectFiles;

        fileChooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file.existsAsFile())
            {
                audioProcessor.loadedVocalSampleFile = file;
                sampleStatusLabel.setText ("Loaded: " + file.getFileName(), juce::dontSendNotification);
            }
        });
    };
    addAndMakeVisible (loadSampleButton);

    // Kirim not awal dari processor ke UI Piano Roll
    {
        const juce::ScopedLock sl (audioProcessor.notesLock);
        pianoRoll.setNotes (audioProcessor.notes);
    }

    // Callback: setiap UI diubah, langsung update ke audio engine
    pianoRoll.onNotesChanged = [this] (const std::vector<VocalNote>& updatedNotes)
    {
        const juce::ScopedLock sl (audioProcessor.notesLock);
        audioProcessor.notes = updatedNotes;
    };

    // Callback: ambil posisi playhead & status play dari FL Studio
    pianoRoll.getPlayheadBeat = [this]()
    {
        return audioProcessor.currentPlayheadBeat.load();
    };

    pianoRoll.isPlayingCallback = [this]()
    {
        return audioProcessor.isPlayingState.load();
    };

    addAndMakeVisible (pianoRoll);
}

VocalSynthAudioProcessorEditor::~VocalSynthAudioProcessorEditor() {}

void VocalSynthAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1a1b24));
}

void VocalSynthAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (14);

    auto topBar = area.removeFromTop (52);
    loadSampleButton.setBounds (topBar.removeFromRight (200).reduced (0, 6));
    titleLabel.setBounds (topBar.removeFromTop (28));
    sampleStatusLabel.setBounds (topBar);

    area.removeFromTop (8);
    pianoRoll.setBounds (area);
}
