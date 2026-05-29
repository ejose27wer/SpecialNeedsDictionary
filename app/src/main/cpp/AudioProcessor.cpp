#include "AudioProcessor.h"
#include <sstream>
#include <algorithm>
#include <unordered_map>

namespace specialneedsdictionary {

    AudioProcessor::AudioProcessor() = default;

    AudioProcessor::SpeechParams AudioProcessor::prepareDefinition(
            const std::string& word,
            const std::string& definition,
            float targetRate) const {
        SpeechParams p;
        p.rate         = targetRate;
        p.pitch        = 1.0f;
        p.languageCode = 0;  // en-US
        p.pauseWords   = false;
        p.spellMode    = false;

        // Build TTS text: word first, then definition
        std::string clean = cleanForTTS(word + ". " + definition);
        p.text = buildSSML(clean, targetRate, 1.0f);
        return p;
    }

    AudioProcessor::SpeechParams AudioProcessor::prepareSpelling(
            const std::string& word) const {
        SpeechParams p;
        p.rate      = 0.6f;  // Slower for spelling
        p.pitch     = 1.0f;
        p.spellMode = true;

        // Build spelled version: "A... P... P... L... E..."
        std::string spelled;
        for (size_t i = 0; i < word.size(); ++i) {
            if (i > 0) spelled += "... ";
            spelled += static_cast<char>(std::toupper(word[i]));
        }
        p.text = word + ". Spelled: " + spelled;
        return p;
    }

    AudioProcessor::SpeechParams AudioProcessor::preparePhonetic(
            const std::string& phonetic) const {
        SpeechParams p;
        p.rate  = 0.7f;
        p.pitch = 1.1f;
        p.text  = cleanForTTS(phonetic);
        return p;
    }

    std::string AudioProcessor::cleanForTTS(const std::string& text) const {
        // Remove IPA markers and clean up for TTS
        std::string result;
        result.reserve(text.size());
        for (char c : text) {
            // Keep ASCII printable; strip IPA special chars
            if (c >= 0x20 && c < 0x7F) result += c;
            else result += ' ';
        }
        return expandAbbreviations(result);
    }

    std::string AudioProcessor::expandAbbreviations(const std::string& text) const {
        static const std::unordered_map<std::string, std::string> abbrevs = {
                {"adj.", "adjective"}, {"adv.", "adverb"}, {"n.", "noun"},
                {"v.", "verb"}, {"prep.", "preposition"}, {"conj.", "conjunction"},
                {"abbr.", "abbreviation"}, {"pl.", "plural"}, {"sing.", "singular"},
                {"esp.", "especially"}, {"e.g.", "for example"}, {"i.e.", "that is"},
                {"etc.", "etcetera"}, {"vs.", "versus"}, {"approx.", "approximately"},
        };
        std::string result = text;
        for (const auto& kv : abbrevs) {
            size_t pos = 0;
            while ((pos = result.find(kv.first, pos)) != std::string::npos) {
                result.replace(pos, kv.first.size(), kv.second);
                pos += kv.second.size();
            }
        }
        return result;
    }

    std::string AudioProcessor::buildSSML(const std::string& text,
                                          float rate, float pitch) const {
        // Android TTS supports a subset of SSML
        std::ostringstream ss;
        ss << "<speak>";
        ss << "<prosody rate=\"" << static_cast<int>(rate * 100) << "%\""
           << " pitch=\"" << (pitch >= 1.0f ? "+" : "")
           << static_cast<int>((pitch - 1.0f) * 50) << "%\">";
        ss << text;
        ss << "</prosody></speak>";
        return ss.str();
    }

    std::vector<std::string> AudioProcessor::splitSentences(
            const std::string& text) const {
        std::vector<std::string> sentences;
        std::string current;
        for (char c : text) {
            current += c;
            if (c == '.' || c == '!' || c == '?') {
                // Trim
                while (!current.empty() && current.front() == ' ') current.erase(0,1);
                if (!current.empty()) sentences.push_back(current);
                current.clear();
            }
        }
        if (!current.empty()) sentences.push_back(current);
        return sentences;
    }

} // namespace specialwords