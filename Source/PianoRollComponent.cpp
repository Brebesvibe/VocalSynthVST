#include "PianoRollComponent.h"

PianoRollComponent::PianoRollComponent() {
    // Contoh awal biar langsung terlihat saat VST dibuka
    notes.push_back({60, 0.0, 1.0, "a"});
    notes.push_back({62, 1.0, 1.0, "ku"});
    notes.push_back({64, 2.0, 2.0, "nya"});

    lyricEditor.setMultiLine(false);
    lyricEditor.setReturnKeyStartsNewLine(false);
    lyricEditor.onReturnKey = [this]() { commitLyricEdit(); };
    lyricEditor.onFocusLost = [this]() { commitLyricEdit(); };
    addChildComponent(lyricEditor);
}

void PianoRollComponent::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xff1e1e24));

    int numRows = highestMidiNote - lowestMidiNote + 1;
    int totalWidth = getWidth();

    // Gambar grid horizontal (tuts piano)
    for (int i = 0; i < numRows; ++i) {
        int midi = highestMidiNote - i;
        int y = i * noteHeight;
        int pitchClass = midi % 12;
        bool isBlackKey = (pitchClass == 1 || pitchClass == 3 || pitchClass == 6 || pitchClass == 8 || pitchClass == 10);

        g.setColour(isBlackKey ? juce::Colour(0xff26262e) : juce::Colour(0xff2e2e38));
        g.fillRect(0, y, totalWidth, noteHeight);

        g.setColour(juce::Colour(0xff3c3c48));
        g.drawHorizontalLine(y + noteHeight, 0.0f, (float)totalWidth);
    }

    // Gambar grid vertikal (beat)
    for (int x = 0; x < totalWidth; x += pixelsPerBeat) {
        g.setColour(juce::Colour(0xff444454));
        g.drawVerticalLine(x, 0.0f, (float)getHeight());
    }

    // Gambar batang nada MIDI + teks lirik
    for (const auto& note : notes) {
        auto bounds = getNoteBounds(note);
        g.setColour(juce::Colour(0xff4f9cff));
        g.fillRoundedRectangle(bounds.toFloat(), 4.0f);

        g.setColour(juce::Colours::white);
        g.drawRoundedRectangle(bounds.toFloat(), 4.0f, 1.0f);
        g.setFont(13.0f);
        g.drawText(note.lyric, bounds.reduced(4, 0), juce::Justification::centredLeft, true);
    }
}

void PianoRollComponent::resized() {}

juce::Rectangle<int> PianoRollComponent::getNoteBounds(const VocalNote& note) const {
    int row = highestMidiNote - note.midiNote;
    int x = static_cast<int>(note.startBeat * pixelsPerBeat);
    int y = row * noteHeight + 1;
    int w = static_cast<int>(note.lengthBeats * pixelsPerBeat) - 2;
    return { x, y, w, noteHeight - 2 };
}

int PianoRollComponent::findNoteIndexAt(juce::Point<int> pos) const {
    for (int i = 0; i < (int)notes.size(); ++i) {
        if (getNoteBounds(notes[i]).contains(pos))
            return i;
    }
    return -1;
}

void PianoRollComponent::mouseDown(const juce::MouseEvent& event) {
    if (event.mods.isLeftButtonDown() && findNoteIndexAt(event.getPosition()) == -1) {
        // Klik di area kosong -> tambah not baru
        int row = event.y / noteHeight;
        int midi = highestMidiNote - row;
        double beat = std::floor(event.x / (double)pixelsPerBeat);

        if (midi >= lowestMidiNote && midi <= highestMidiNote) {
            notes.push_back({midi, beat, 1.0, "la"});
            repaint();
        }
    }
}

void PianoRollComponent::mouseDoubleClick(const juce::MouseEvent& event) {
    int idx = findNoteIndexAt(event.getPosition());
    if (idx != -1) {
        editingNoteIndex = idx;
        auto bounds = getNoteBounds(notes[idx]);
        lyricEditor.setBounds(bounds);
        lyricEditor.setText(notes[idx].lyric, false);
        lyricEditor.setVisible(true);
        lyricEditor.grabKeyboardFocus();
        lyricEditor.selectAll();
    }
}

void PianoRollComponent::commitLyricEdit() {
    if (editingNoteIndex >= 0 && editingNoteIndex < (int)notes.size()) {
        notes[editingNoteIndex].lyric = lyricEditor.getText();
    }
    lyricEditor.setVisible(false);
    editingNoteIndex = -1;
    repaint();
}
