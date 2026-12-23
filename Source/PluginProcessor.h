#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PianoRollComponent.h"
#include "VoiceEngine.h"

#include <vector>
#include <atomic>

class VocalSynthAudioProcessor : public juce::AudioProcessor
{
public:
    VocalSynthAudioProcessor();
    ~VocalSynthAudioProcessor() override;

    bool loadVoiceModel (const juce::File& modelFile) { return voiceEngine.loadModel (modelFile); }
    bool isVoiceModelLoaded() const { return voiceEngine.isModelLoaded(); }
    juce::String getLoadedModelName() const { return voiceEngine.getLoadedModelName(); }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::File loadedVocalSampleFile;

    // Data not MIDI yang dipakai bareng oleh UI Piano Roll & Audio Engine
    std::vector<VocalNote> notes;
    juce::CriticalSection notesLock;

    // Posisi playhead (dalam beat 0.0 - 4.0) untuk digambar di UI
    std::atomic<double> currentPlayheadBeat { 0.0 };
    std::atomic<bool> isPlayingState { false };

    // Kontrol suara dasar & transportasi internal dari UI
    std::atomic<float> masterVolume { 0.8f };          // 0.0 - 1.0
    std::atomic<float> formantShift { 0.0f };          // -12.0 s/d +12.0
    std::atomic<float> pitchShiftSemitones { 0.0f };   // -12.0 s/d +12.0 semitone
    std::atomic<bool> internalPlaying { false };       // Play/Stop internal di dalam plugin
    std::atomic<int> previewMidiNote { -1 };           // -1 jika tidak ada tuts yang ditekan

private:
    double currentSampleRate = 44100.0;
    double currentPhase = 0.0;
    double internalBeat = 0.0;
    VoiceEngine voiceEngine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalSynthAudioProcessor)
};
