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

    juce::TextButton loadVocalButton { "Load Vocal Sample (.wav)" };
    juce::Label statusLabel;
    PianoRollComponent pianoRoll;
    juce::Viewport pianoRollViewport;

    std::unique_ptr<juce::FileChooser> fileChooser;

    void openVocalFileChooser();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalSynthAudioProcessorEditor)
};
