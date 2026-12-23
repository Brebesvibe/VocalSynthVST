#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "PianoRollComponent.h"

class VocalSynthAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    VocalSynthAudioProcessorEditor (VocalSynthAudioProcessor&);
    ~VocalSynthAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    VocalSynthAudioProcessor& audioProcessor;

    juce::Label titleLabel;
    juce::Label sampleStatusLabel;
    juce::TextButton loadSampleButton;
    std::unique_ptr<juce::FileChooser> fileChooser;

    juce::TextButton loadModelButton { "Load AI Model (.onnx)" };
    juce::Label modelStatusLabel;
    std::unique_ptr<juce::FileChooser> modelFileChooser;

    // Viewport supaya Piano Roll bisa digeser kanan-kiri & atas-bawah
    juce::Viewport pianoRollViewport;
    PianoRollComponent pianoRoll;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalSynthAudioProcessorEditor)
};
