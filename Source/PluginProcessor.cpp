#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "PhonemeEngine.h"
#include <cmath>

VocalSynthAudioProcessor::VocalSynthAudioProcessor()
     : AudioProcessor (BusesProperties()
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    // Not contoh awal lirik Bahasa Inggris untuk pengetesan Fase 4
    notes.push_back({ 60, 0.0, 1.0, "i" });    // C4 -> bunyi "EE"
    notes.push_back({ 62, 1.0, 1.0, "love" }); // D4 -> bunyi "AH"
    notes.push_back({ 64, 2.0, 2.0, "you" });  // E4 -> bunyi "OO"
}

VocalSynthAudioProcessor::~VocalSynthAudioProcessor() {}

const juce::String VocalSynthAudioProcessor::getName() const { return JucePlugin_Name; }
bool VocalSynthAudioProcessor::acceptsMidi() const { return true; }
bool VocalSynthAudioProcessor::producesMidi() const { return false; }
bool VocalSynthAudioProcessor::isMidiEffect() const { return false; }
double VocalSynthAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int VocalSynthAudioProcessor::getNumPrograms() { return 1; }
int VocalSynthAudioProcessor::getCurrentProgram() { return 0; }
void VocalSynthAudioProcessor::setCurrentProgram (int) {}
const juce::String VocalSynthAudioProcessor::getProgramName (int) { return {}; }
void VocalSynthAudioProcessor::changeProgramName (int, const juce::String&) {}

void VocalSynthAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    currentPhase = 0.0;
}

void VocalSynthAudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool VocalSynthAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return true;
}
#endif

void VocalSynthAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    auto* ph = getPlayHead();
    if (ph == nullptr)
    {
        isPlayingState.store (false);
        return;
    }

    auto positionOpt = ph->getPosition();
    if (!positionOpt.hasValue() || !positionOpt->getIsPlaying())
    {
        isPlayingState.store (false);
        return;
    }

    auto ppqOpt = positionOpt->getPpqPosition();
    if (!ppqOpt.hasValue())
    {
        isPlayingState.store (false);
        return;
    }

    isPlayingState.store (true);

    double currentPpq = *ppqOpt;
    double bpm = positionOpt->getBpm().orFallback (120.0);
    double beatsPerSample = (bpm / 60.0) / currentSampleRate;

    double loopHead = std::fmod (currentPpq, 4.0);
    if (loopHead < 0.0) loopHead += 4.0;
    currentPlayheadBeat.store (loopHead);

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    std::vector<VocalNote> activeNotes;
    {
        const juce::ScopedLock sl (notesLock);
        activeNotes = notes;
    }

    for (int sample = 0; sample < numSamples; ++sample)
    {
        double samplePpq = currentPpq + (sample * beatsPerSample);
        double loopPpq = std::fmod (samplePpq, 4.0);
        if (loopPpq < 0.0) loopPpq += 4.0;

        float sampleValue = 0.0f;
        int playingMidiNote = -1;
        juce::String activeLyric;

        for (const auto& note : activeNotes)
        {
            if (loopPpq >= note.startBeat && loopPpq < (note.startBeat + note.lengthBeats))
            {
                playingMidiNote = note.midiNote;
                activeLyric = note.lyric;
                break;
            }
        }

        if (playingMidiNote >= 0)
        {
            double freq = juce::MidiMessage::getMidiNoteInHertz (playingMidiNote);
            double phaseIncrement = (2.0 * juce::MathConstants<double>::pi * freq) / currentSampleRate;
            currentPhase += phaseIncrement;
            if (currentPhase >= 2.0 * juce::MathConstants<double>::pi)
                currentPhase -= 2.0 * juce::MathConstants<double>::pi;

            // Ambil parameter formant berdasarkan lirik Bahasa Inggris
            juce::String phoneme = PhonemeEngine::textToPhoneme (activeLyric);
            VowelFormant formant = PhonemeEngine::getFormantForVowel (phoneme);

            // Sintesis vokal sederhana berbasis harmonik formant (F1 & F2)
            double f1Ratio = formant.f1 / freq;
            double f2Ratio = formant.f2 / freq;

            double wave = 0.50 * std::sin (currentPhase)
                        + 0.30 * std::sin (currentPhase * std::round (f1Ratio))
                        + 0.20 * std::sin (currentPhase * std::round (f2Ratio));

            sampleValue = static_cast<float> (wave * 0.22 * formant.gain);
        }

        for (int ch = 0; ch < numChannels; ++ch)
        {
            buffer.setSample (ch, sample, sampleValue);
        }
    }
}

bool VocalSynthAudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* VocalSynthAudioProcessor::createEditor()
{
    return new VocalSynthAudioProcessorEditor (*this);
}

void VocalSynthAudioProcessor::getStateInformation (juce::MemoryBlock&) {}
void VocalSynthAudioProcessor::setStateInformation (const void*, int) {}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalSynthAudioProcessor();
}
