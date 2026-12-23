#include "PluginProcessor.h"
#include "PluginEditor.h"

VocalSynthAudioProcessorEditor::VocalSynthAudioProcessorEditor (VocalSynthAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (820, 480);

    // Judul UI
    titleLabel.setText ("VocalSynthVST - Phase 5 (ONNX AI Engine)", juce::dontSendNotification);
    titleLabel.setFont (juce::Font (18.0f, juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (titleLabel);

    // Info status sampel vokal
    sampleStatusLabel.setText (
        audioProcessor.loadedVocalSampleFile.existsAsFile()
            ? "Sample: " + audioProcessor.loadedVocalSampleFile.getFileName()
            : "No vocal sample loaded",
        juce::dontSendNotification
    );
    sampleStatusLabel.setFont (juce::Font (13.0f));
    sampleStatusLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible (sampleStatusLabel);

    // Info status model AI (.onnx)
    modelStatusLabel.setText (
        audioProcessor.isVoiceModelLoaded()
            ? "Model: " + audioProcessor.getLoadedModelName()
            : "No AI model loaded",
        juce::dontSendNotification
    );
    modelStatusLabel.setFont (juce::Font (13.0f));
    modelStatusLabel.setColour (juce::Label::textColourId, juce::Colours::lightgreen);
    addAndMakeVisible (modelStatusLabel);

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
                sampleStatusLabel.setText ("Sample: " + file.getFileName(), juce::dontSendNotification);
            }
        });
    };
    addAndMakeVisible (loadSampleButton);

    // Tombol load AI model (.onnx)
    loadModelButton.setButtonText ("Load AI Model (.onnx)");
    loadModelButton.onClick = [this]()
    {
        modelFileChooser = std::make_unique<juce::FileChooser> (
            "Select an AI Voice Model (.onnx)",
            juce::File {},
            "*.onnx"
        );

        auto chooserFlags = juce::FileBrowserComponent::openMode
                          | juce::FileBrowserComponent::canSelectFiles;

        modelFileChooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file.existsAsFile())
            {
                bool loaded = audioProcessor.loadVoiceModel (file);
                modelStatusLabel.setText (
                    loaded ? "Model: " + audioProcessor.getLoadedModelName()
                           : "Model load failed",
                    juce::dontSendNotification
                );
            }
        });
    };
    addAndMakeVisible (loadModelButton);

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

    // Ukuran kanvas Piano Roll lebih besar dari jendela supaya scrollbar aktif
    pianoRoll.setSize (1800, 960);

    // Masukkan Piano Roll ke dalam Viewport agar bisa geser kanan-kiri & atas-bawah
    pianoRollViewport.setViewedComponent (&pianoRoll, false);
    pianoRollViewport.setScrollBarsShown (true, true);
    pianoRollViewport.setScrollBarThickness (14);
    addAndMakeVisible (pianoRollViewport);
}

VocalSynthAudioProcessorEditor::~VocalSynthAudioProcessorEditor() {}

void VocalSynthAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1a1b24));
}

void VocalSynthAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (14);

    auto topBar = area.removeFromTop (64);
    auto buttonArea = topBar.removeFromRight (380);
    loadModelButton.setBounds (buttonArea.removeFromRight (180).reduced (0, 12));
    buttonArea.removeFromRight (8);
    loadSampleButton.setBounds (buttonArea.reduced (0, 12));

    titleLabel.setBounds (topBar.removeFromTop (26));
    sampleStatusLabel.setBounds (topBar.removeFromTop (18));
    modelStatusLabel.setBounds (topBar);

    area.removeFromTop (8);
    pianoRollViewport.setBounds (area);
}
