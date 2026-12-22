#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

struct VocalNote {
    int midiNote;        // 0 - 127 (misal 60 = C4)
    double startBeat;    // Posisi awal dalam ketukan
    double lengthBeats;  // Panjang not
    juce::String lyric;  // Teks lirik / suku kata
};

class PianoRollComponent : public juce::Component {
public:
    PianoRollComponent();
    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;

    const std::vector<VocalNote>& getNotes() const { return notes; }

private:
    std::vector<VocalNote> notes;
    juce::TextEditor lyricEditor;
    int editingNoteIndex = -1;

    static constexpr int lowestMidiNote = 48;  // C3
    static constexpr int highestMidiNote = 84; // C6
    static constexpr int noteHeight = 22;
    static constexpr int pixelsPerBeat = 80;

    juce::Rectangle<int> getNoteBounds(const VocalNote& note) const;
    int findNoteIndexAt(juce::Point<int> pos) const;
    void commitLyricEdit();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PianoRollComponent)
};
