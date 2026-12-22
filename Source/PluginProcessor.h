#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

struct VocalNote {
    int midiNote;        // 0 - 127 (misal 60 = C4)
    double startBeat;    // Posisi awal dalam ketukan
    double lengthBeats;  // Panjang not
    juce::String lyric;  // Teks lirik / suku kata
};

class VocalSynthAudioProcessor : public juce::AudioProcessor
{
public:
    VocalSynthAudioProcessor();
    ~VocalSynthAudioProcessor() override;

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

private:
    double currentSampleRate = 44100.0;
    double currentPhase = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalSynthAudioProcessor)
};
