#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "PhonemeEngine.h"
#include <cmath>

VocalSynthAudioProcessor::VocalSynthAudioProcessor()
     : AudioProcessor (BusesProperties()
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    // Not contoh awal lirik Bahasa Inggris
    notes.push_back ({ 60, 0.0, 1.0, "i" });    // C4 -> bunyi "EE"
    notes.push_back ({ 62, 1.0, 1.0, "love" }); // D4 -> bunyi "AH"
    notes.push_back ({ 64, 2.0, 2.0, "you" });  // E4 -> bunyi "OO"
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
    currentSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
    currentPhase = 0.0;
    internalBeat = 0.0;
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

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
        return;

    // Baca parameter kontrol suara dari UI
    const float vol = masterVolume.load();
    const float formantSt = formantShift.load();
    const float pitchSt = pitchShiftSemitones.load();
    const int keyPreview = previewMidiNote.load();
    const bool uiPlaying = internalPlaying.load();

    // Faktor pengali pergeseran frekuensi formant (2^(semitone/12))
    const double formantScale = std::pow (2.0, static_cast<double> (formantSt) / 12.0);

    // Cek status playhead dari FL Studio
    bool dawPlaying = false;
    double currentPpq = internalBeat;
    double bpm = 120.0;

    if (auto* ph = getPlayHead())
    {
        if (auto positionOpt = ph->getPosition())
        {
            bpm = positionOpt->getBpm().orFallback (120.0);
            if (positionOpt->getIsPlaying())
            {
                if (auto ppqOpt = positionOpt->getPpqPosition())
                {
                    dawPlaying = true;
                    currentPpq = *ppqOpt;
                }
            }
        }
    }

    const bool seqPlaying = dawPlaying || uiPlaying;
    isPlayingState.store (dawPlaying);

    // Jika tidak ada playhead DAW, tidak ada play internal, dan tidak ada tuts yang ditekan -> diam
    if (!seqPlaying && keyPreview < 0)
        return;

    const double beatsPerSample = (bpm / 60.0) / currentSampleRate;

    if (dawPlaying)
    {
        double loopHead = std::fmod (currentPpq, 4.0);
        if (loopHead < 0.0) loopHead += 4.0;
        currentPlayheadBeat.store (loopHead);
    }
    else if (uiPlaying)
    {
        double loopHead = std::fmod (internalBeat, 4.0);
        if (loopHead < 0.0) loopHead += 4.0;
        currentPlayheadBeat.store (loopHead);
        internalBeat += numSamples * beatsPerSample;
        if (internalBeat >= 4.0)
            internalBeat = std::fmod (internalBeat, 4.0);
    }

    std::vector<VocalNote> activeNotes;
    if (seqPlaying)
    {
        const juce::ScopedLock sl (notesLock);
        activeNotes = notes;
    }

    for (int sample = 0; sample < numSamples; ++sample)
    {
        int playingMidiNote = -1;
        juce::String activeLyric = "ah";

        if (keyPreview >= 0)
        {
            // Prioritas bunyi preview saat tuts piano di sebelah kiri diklik
            playingMidiNote = keyPreview;
            activeLyric = "la";
        }
        else if (seqPlaying)
        {
            double samplePpq = currentPpq + (sample * beatsPerSample);
            double loopPpq = std::fmod (samplePpq, 4.0);
            if (loopPpq < 0.0) loopPpq += 4.0;

            for (const auto& note : activeNotes)
            {
                if (loopPpq >= note.startBeat && loopPpq < (note.startBeat + note.lengthBeats))
                {
                    playingMidiNote = note.midiNote;
                    activeLyric = note.lyric;
                    break;
                }
            }
        }

        float sampleValue = 0.0f;

        if (playingMidiNote >= 0)
        {
            double shiftedMidi = static_cast<double> (playingMidiNote) + static_cast<double> (pitchSt);
            double freq = 440.0 * std::pow (2.0, (shiftedMidi - 69.0) / 12.0);

            double phaseIncrement = (2.0 * juce::MathConstants<double>::pi * freq) / currentSampleRate;
            currentPhase += phaseIncrement;
            if (currentPhase >= 2.0 * juce::MathConstants<double>::pi)
                currentPhase -= 2.0 * juce::MathConstants<double>::pi;

            // Ambil parameter formant berdasarkan lirik Bahasa Inggris + terapkan Formant Shift
            juce::String phoneme = PhonemeEngine::textToPhoneme (activeLyric);
            VowelFormant formant = PhonemeEngine::getFormantForVowel (phoneme);

            double f1Freq = formant.f1 * formantScale;
            double f2Freq = formant.f2 * formantScale;

            double f1Harmonic = juce::jmax (1.0, std::round (f1Freq / freq));
            double f2Harmonic = juce::jmax (1.0, std::round (f2Freq / freq));

            double wave = 0.50 * std::sin (currentPhase)
                        + 0.30 * std::sin (currentPhase * f1Harmonic)
                        + 0.20 * std::sin (currentPhase * f2Harmonic);

            sampleValue = static_cast<float> (wave * 0.28 * formant.gain * vol);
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
