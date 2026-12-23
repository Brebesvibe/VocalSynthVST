#include "PianoRollComponent.h"

PianoRollComponent::PianoRollComponent()
{
    addChildComponent (lyricEditor);
    lyricEditor.setJustification (juce::Justification::centredLeft);
    lyricEditor.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff1e1e2e));
    lyricEditor.setColour (juce::TextEditor::textColourId, juce::Colours::white);
    lyricEditor.setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff5ca9ff));
    lyricEditor.onReturnKey = [this]() { finishEditingLyric(); };
    lyricEditor.onFocusLost = [this]() { finishEditingLyric(); };

    // Refresh tampilan ~30 fps agar garis playhead bergerak mulus
    startTimerHz (30);
}

PianoRollComponent::~PianoRollComponent()
{
    stopTimer();
}

void PianoRollComponent::timerCallback()
{
    repaint();
}

void PianoRollComponent::setNotes (const std::vector<VocalNote>& newNotes)
{
    notes = newNotes;
    repaint();
}

bool PianoRollComponent::isBlackKey (int midiNote) const
{
    int semitone = midiNote % 12;
    return (semitone == 1 || semitone == 3 || semitone == 6 || semitone == 8 || semitone == 10);
}

juce::String PianoRollComponent::getNoteName (int midiNote) const
{
    static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    int octave = (midiNote / 12) - 1;
    return juce::String (names[midiNote % 12]) + juce::String (octave);
}

juce::Rectangle<float> PianoRollComponent::getNoteRect (const VocalNote& note) const
{
    float gridWidth = static_cast<float> (getWidth() - keyWidth);
    float rowHeight = static_cast<float> (getHeight()) / numRows;

    float x = keyWidth + static_cast<float> ((note.startBeat / totalBeats) * gridWidth);
    float w = static_cast<float> ((note.lengthBeats / totalBeats) * gridWidth);
    int rowIndex = maxMidi - note.midiNote;
    float y = rowIndex * rowHeight;

    return { x, y + 1.0f, w - 1.0f, rowHeight - 2.0f };
}

void PianoRollComponent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    float gridWidth = bounds.getWidth() - keyWidth;
    float rowHeight = bounds.getHeight() / numRows;

    // 1. Background grid
    g.fillAll (juce::Colour (0xff23242d));

    // 2. Gambar baris grid & tuts piano di sisi kiri
    for (int i = 0; i < numRows; ++i)
    {
        int midiNote = maxMidi - i;
        float y = i * rowHeight;
        bool black = isBlackKey (midiNote);
        bool isActive = (midiNote == activeKeyMidi);

        // Baris grid
        g.setColour (black ? juce::Colour (0xff1d1e26) : juce::Colour (0xff282a36));
        g.fillRect (static_cast<float> (keyWidth), y, gridWidth, rowHeight);

        g.setColour (juce::Colour (0xff343746));
        g.drawHorizontalLine (static_cast<int> (y), static_cast<float> (keyWidth), bounds.getWidth());

        // Tuts piano kiri (berubah biru saat ditekan)
        if (isActive)
            g.setColour (juce::Colour (0xff4f9eff));
        else
            g.setColour (black ? juce::Colour (0xff181920) : juce::Colour (0xffeaecef));

        g.fillRect (0.0f, y, static_cast<float> (keyWidth - 1), rowHeight);

        g.setColour (juce::Colour (0xff44475a));
        g.drawRect (0.0f, y, static_cast<float> (keyWidth), rowHeight, 0.5f);

        // Label nama nada (C3, C4, C5, dan not putih)
        if (midiNote % 12 == 0 || !black)
        {
            g.setColour (isActive ? juce::Colours::white
                                  : (black ? juce::Colours::lightgrey : juce::Colour (0xff222222)));
            g.setFont (midiNote % 12 == 0 ? 11.0f : 9.5f);
            g.drawText (getNoteName (midiNote),
                        4, static_cast<int> (y), keyWidth - 8, static_cast<int> (rowHeight),
                        juce::Justification::centredRight);
        }
    }

    // 3. Garis vertikal ketukan (grid beat & subdivisi)
    for (int b = 0; b <= static_cast<int> (totalBeats * 2); ++b)
    {
        float x = keyWidth + (static_cast<float> (b) / (totalBeats * 2.0f)) * gridWidth;
        bool isFullBeat = (b % 2 == 0);
        g.setColour (isFullBeat ? juce::Colour (0xff4a4f63) : juce::Colour (0xff2f3240));
        g.drawVerticalLine (static_cast<int> (x), 0.0f, bounds.getHeight());
    }

    // 4. Gambar batang not + teks lirik
    for (size_t i = 0; i < notes.size(); ++i)
    {
        auto rect = getNoteRect (notes[i]);
        g.setColour (juce::Colour (0xff4f9eff));
        g.fillRoundedRectangle (rect, 3.0f);

        g.setColour (juce::Colour (0xff2255aa));
        g.drawRoundedRectangle (rect, 3.0f, 1.0f);

        g.setColour (juce::Colours::white);
        g.setFont (12.0f);
        g.drawText (notes[i].lyric, rect.reduced (4.0f, 0.0f), juce::Justification::centredLeft, true);
    }

    // 5. Garis playhead berjalan dari FL Studio
    if (getPlayheadBeat != nullptr)
    {
        double beat = getPlayheadBeat();
        float playX = keyWidth + static_cast<float> ((beat / totalBeats) * gridWidth);

        bool playing = (isPlayingCallback != nullptr) ? isPlayingCallback() : false;
        g.setColour (playing ? juce::Colour (0xff00ff99) : juce::Colour (0xffffaa00));
        g.drawVerticalLine (static_cast<int> (playX), 0.0f, bounds.getHeight());
        g.fillRect (playX - 1.0f, 0.0f, 2.5f, bounds.getHeight());
    }
}

void PianoRollComponent::resized() {}

void PianoRollComponent::mouseDown (const juce::MouseEvent& e)
{
    if (editingNoteIndex >= 0)
        finishEditingLyric();

    // Klik kiri di tuts piano sebelah kiri
    if (e.x <= keyWidth && e.mods.isLeftButtonDown())
    {
        float rowHeight = static_cast<float> (getHeight()) / numRows;
        int rowIndex = static_cast<int> (e.y / rowHeight);
        int midiNote = juce::jlimit (minMidi, maxMidi, maxMidi - rowIndex);

        activeKeyMidi = midiNote;
        if (onKeyPressed != nullptr)
            onKeyPressed (midiNote, true);
        repaint();
        return;
    }

    // Klik kanan pada not untuk menghapus
    if (e.mods.isRightButtonDown())
    {
        for (int i = static_cast<int> (notes.size()) - 1; i >= 0; --i)
        {
            if (getNoteRect (notes[i]).contains (e.position))
            {
                notes.erase (notes.begin() + i);
                if (onNotesChanged != nullptr)
                    onNotesChanged (notes);
                repaint();
                return;
            }
        }
        return;
    }

    // Klik kiri di area kosong grid untuk menambah not baru (snap setengah beat)
    if (e.x > keyWidth)
    {
        for (const auto& note : notes)
        {
            if (getNoteRect (note).contains (e.position))
                return; // Klik di atas not yang sudah ada
        }

        float gridWidth = static_cast<float> (getWidth() - keyWidth);
        float rowHeight = static_cast<float> (getHeight()) / numRows;

        int rowIndex = static_cast<int> (e.y / rowHeight);
        int midiNote = juce::jlimit (minMidi, maxMidi, maxMidi - rowIndex);

        double rawBeat = ((e.x - keyWidth) / gridWidth) * totalBeats;
        double snappedBeat = std::floor (rawBeat * 2.0) / 2.0;

        notes.push_back ({ midiNote, snappedBeat, 0.5, "la" });
        if (onNotesChanged != nullptr)
            onNotesChanged (notes);
        repaint();
    }
}

void PianoRollComponent::mouseUp (const juce::MouseEvent&)
{
    if (activeKeyMidi >= 0)
    {
        int releasedMidi = activeKeyMidi;
        activeKeyMidi = -1;
        if (onKeyPressed != nullptr)
            onKeyPressed (releasedMidi, false);
        repaint();
    }
}

void PianoRollComponent::mouseDoubleClick (const juce::MouseEvent& e)
{
    for (int i = 0; i < static_cast<int> (notes.size()); ++i)
    {
        auto rect = getNoteRect (notes[i]);
        if (rect.contains (e.position))
        {
            editingNoteIndex = i;
            lyricEditor.setText (notes[i].lyric, false);
            lyricEditor.setBounds (rect.toNearestInt());
            lyricEditor.setVisible (true);
            lyricEditor.grabKeyboardFocus();
            lyricEditor.selectAll();
            return;
        }
    }
}

void PianoRollComponent::finishEditingLyric()
{
    if (editingNoteIndex >= 0 && editingNoteIndex < static_cast<int> (notes.size()))
    {
        notes[editingNoteIndex].lyric = lyricEditor.getText();
        if (onNotesChanged != nullptr)
            onNotesChanged (notes);
    }
    editingNoteIndex = -1;
    lyricEditor.setVisible (false);
    repaint();
}
