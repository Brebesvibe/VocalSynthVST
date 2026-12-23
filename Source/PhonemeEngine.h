#pragma once
#include <juce_core/juce_core.h>
#include <vector>
#include <cmath>

// Struktur parameter Formant Filter (F1, F2, F3) untuk meniru warna suara vokal manusia
struct VowelFormant {
    float f1;   // Frekuensi Formant 1 (Hz)
    float f2;   // Frekuensi Formant 2 (Hz)
    float f3;   // Frekuensi Formant 3 (Hz)
    float gain; // Penguatan volume relatif
};

class PhonemeEngine
{
public:
    // Mengubah teks lirik Bahasa Inggris (misal: "you", "me", "love", "sky", "go")
    // menjadi simbol fonem vokal utama yang akurat untuk pengucapan Inggris
    static juce::String textToPhoneme (const juce::String& lyric)
    {
        juce::String lower = lyric.trim().toLowerCase();
        if (lower.isEmpty())
            return "a";

        // 1. Cek pola kata/kombinasi huruf vokal khas Bahasa Inggris terlebih dahulu
        if (lower.contains ("oo") || lower.contains ("ou") || lower == "you" || lower == "to" || lower == "do")
            return "u"; // contoh: "you", "moon", "soon", "do" -> bunyi "oo/u"

        if (lower.contains ("ee") || lower.contains ("ea") || lower.contains ("ie") || lower == "me" || lower == "we" || lower == "be")
            return "i"; // contoh: "me", "see", "dream", "feel" -> bunyi "ee/i"

        if (lower.contains ("oa") || lower.contains ("ow") || lower == "go" || lower == "no" || lower == "so")
            return "o"; // contoh: "go", "know", "slow", "road" -> bunyi "oh/o"

        if (lower.contains ("ai") || lower.contains ("ay") || lower.contains ("ey"))
            return "e"; // contoh: "stay", "rain", "day", "hey" -> bunyi "eh/e"

        if (lower.contains ("ah") || lower.contains ("ar") || lower.contains ("aw") || lower == "la" || lower == "love")
            return "a"; // contoh: "star", "la", "heart" -> bunyi "ah/a"

        // 2. Fallback huruf vokal tunggal jika tidak cocok pola di atas
        if (lower.containsChar ('a')) return "a";
        if (lower.containsChar ('i') || lower.containsChar ('y')) return "i";
        if (lower.containsChar ('u')) return "u";
        if (lower.containsChar ('e')) return "e";
        if (lower.containsChar ('o')) return "o";

        return "a";
    }

    // Mengambil frekuensi Formant untuk tiap huruf vokal (karakter suara manusia standar)
    static VowelFormant getFormantForVowel (const juce::String& phoneme)
    {
        if (phoneme == "a") return { 730.0f, 1090.0f, 2440.0f, 1.0f };  // Vokal "AH" (star, la, heart)
        if (phoneme == "i") return { 270.0f, 2290.0f, 3010.0f, 0.9f };  // Vokal "EE" (me, see, feel)
        if (phoneme == "u") return { 300.0f,  870.0f, 2240.0f, 0.95f }; // Vokal "OO" (you, moon, do)
        if (phoneme == "e") return { 530.0f, 1840.0f, 2480.0f, 0.9f };  // Vokal "EH" (stay, day, hey)
        if (phoneme == "o") return { 570.0f,  840.0f, 2410.0f, 0.95f }; // Vokal "OH" (go, know, slow)

        return { 730.0f, 1090.0f, 2440.0f, 1.0f };
    }
};
