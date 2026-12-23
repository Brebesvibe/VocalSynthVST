#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>
#include <functional>

struct VocalNote {
    int midiNote;        // 0 - 127 (misal 60 = C4)
    double startBeat;    // Posisi awal dalam ketukan
    double lengthBeats;  // Panjang not
    juce::String lyric;  // Teks lirik / suku kata
};

class PianoRollComponent : public juce::Component,
                           public juce::Timer
{
public:
    PianoRollComponent();
    ~PianoRollComponent() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    void timerCallback() override;

    // Callback untuk sinkronisasi dengan AudioProcessor
    std::function<void(const std::vector<VocalNote>&)> onNotesChanged;
    std::function<double()> getPlayheadBeat;
    std::function<bool()> isPlayingCallback;
    std::function<void(int midiNote, bool isPressed)> onKeyPressed;

    void setNotes (const std::vector<VocalNote>& newNotes);

private:
    std::vector<VocalNote> notes;
    juce::TextEditor lyricEditor;
    int editingNoteIndex = -1;
    int activeKeyMidi = -1;

    static constexpr int keyWidth = 56;       // Lebar tuts piano di kiri
    static constexpr int minMidi = 48;        // C3
    static constexpr int maxMidi = 72;        // C5
    static constexpr int numRows = maxMidi - minMidi + 1;
    static constexpr double totalBeats = 4.0; // 1 bar (4 ketukan)

    bool isBlackKey (int midiNote) const;
    juce::String getNoteName (int midiNote) const;
    juce::Rectangle<float> getNoteRect (const VocalNote& note) const;
    void finishEditingLyric();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PianoRollComponent)
};
