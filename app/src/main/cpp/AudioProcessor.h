#pragma once
#include <string>
#include <vector>
#include <functional>

namespace specialneedsdictionary {

/**
 * Audio processing helpers for TTS optimization and phoneme encoding.
 * The actual TTS uses Android's TextToSpeech API; this class prepares
 * the text and speech parameters for best accessibility output.
 */
    class AudioProcessor {
    public:
        struct SpeechParams {
            std::string text;        // Cleaned/optimized text for TTS
            float       rate;        // Speech rate  0.1–3.0 (1.0 = normal)
            float       pitch;       // Pitch  0.1–2.0 (1.0 = normal)
            int         languageCode;// 0=en-US, 1=en-GB, 2=en-AU
            bool        pauseWords;  // Insert SSML pauses between words
            bool        spellMode;   // Spell letter-by-letter
        };

        AudioProcessor();

        // Prepare TTS params for a definition
        SpeechParams prepareDefinition(const std::string& word,
                                       const std::string& definition,
                                       float targetRate = 0.85f) const;

        // Spell-out mode: returns "A... P... P... L... E"
        SpeechParams prepareSpelling(const std::string& word) const;

        // Phonetic pronunciation read
        SpeechParams preparePhonetic(const std::string& phonetic) const;

        // Strip IPA markers for TTS input
        std::string cleanForTTS(const std::string& text) const;

        // Build SSML markup for Android TTS engine
        std::string buildSSML(const std::string& text,
                              float rate, float pitch) const;

        // Segment a definition into sentences
        std::vector<std::string> splitSentences(const std::string& text) const;

    private:
        std::string expandAbbreviations(const std::string& text) const;
    };

} // namespace specialwords