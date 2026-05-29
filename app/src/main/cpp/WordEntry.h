#pragma once
#include <string>
#include <vector>

namespace specialneedsdictionary {

/**
 * Represents a single dictionary entry with all accessibility metadata.
 */
    struct WordEntry {
        // ── Core fields ────────────────────────────────────────────────────────────
        int         id;
        std::string word;
        std::string phonetic;          // IPA phonetic notation  e.g. /ˈæpəl/
        std::string partOfSpeech;      // noun, verb, adjective, concept, etc.
        std::string category;          // color, number, emotion, animal, etc.
        std::string definition;
        std::string exampleSentence;
        std::vector<std::string> synonyms;

        // ── ASL (American Sign Language) ──────────────────────────────────────────
        std::string aslDescription;    // Text description of the sign
        std::string aslVideoPath;      // Asset path to demonstration video
        std::string aslHandshape;      // Hand configuration code  e.g. "A", "B", "5"
        std::string aslMovement;       // Movement description for motion capture
        std::vector<float> aslLandmarks; // 21 hand landmark coordinates (x,y,z * 21)

        // ── Braille ────────────────────────────────────────────────────────────────
        std::string brailleGrade1;     // Grade 1 (letter-by-letter) braille dots
        std::string brailleGrade2;     // Grade 2 (contracted) braille representation
        std::vector<uint8_t> brailleCells; // Raw dot patterns per cell (6-bit each)

        // ── Motion capture ─────────────────────────────────────────────────────────
        std::string motionDescription; // Human-readable gesture description
        std::vector<float> motionKeyframes; // Reference keyframe landmarks for matching

        // ── Audio ──────────────────────────────────────────────────────────────────
        std::string ttsText;           // Optimized TTS string (may differ from definition)
        float       speechRate;        // Suggested TTS rate (0.5–2.0, default 0.9)
        std::string audioFilePath;     // Pre-recorded audio asset if available

        // ── Constructors ───────────────────────────────────────────────────────────
        WordEntry() : id(0), speechRate(0.9f) {}
        WordEntry(int id, const std::string& word, const std::string& pos,
                  const std::string& def)
                : id(id), word(word), partOfSpeech(pos), definition(def), speechRate(0.9f) {}
    };

} // namespace specialwords