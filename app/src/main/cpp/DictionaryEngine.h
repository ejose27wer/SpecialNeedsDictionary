#pragma once
#include "WordEntry.h"
#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include <functional>

namespace specialneedsdictionary {

/**
 * Core dictionary engine — loads, indexes, and searches the word database.
 * All heavy operations run on a background thread; results delivered via callback.
 */
    class DictionaryEngine {
    public:
        using SearchCallback = std::function<void(std::vector<WordEntry>)>;
        using EntryCallback  = std::function<void(const WordEntry*)>;

        DictionaryEngine();
        ~DictionaryEngine();

        // ── Lifecycle ──────────────────────────────────────────────────────────────
        bool initialize(const std::string& jsonAssetPath);
        bool isReady() const { return mReady; }
        int  wordCount() const { return static_cast<int>(mEntries.size()); }

        // ── Lookup ─────────────────────────────────────────────────────────────────
        const WordEntry* findExact(const std::string& word) const;
        const WordEntry* findById(int id) const;

        // ── Search ─────────────────────────────────────────────────────────────────
        std::vector<WordEntry> searchByPrefix(const std::string& prefix,
                                              int maxResults = 20) const;
        std::vector<WordEntry> searchFullText(const std::string& query,
                                              int maxResults = 30) const;
        std::vector<WordEntry> filterByCategory(const std::string& category) const;
        std::vector<WordEntry> filterByPartOfSpeech(const std::string& pos) const;
        std::vector<WordEntry> getAllWords() const { return mEntries; }

        // ── Fuzzy / phonetic search ────────────────────────────────────────────────
        std::vector<WordEntry> fuzzySearch(const std::string& query,
                                           int maxResults = 10) const;
        std::vector<WordEntry> phoneticSearch(const std::string& soundalike,
                                              int maxResults = 10) const;

        // ── ASL gesture matching ───────────────────────────────────────────────────
        const WordEntry* matchByASLLandmarks(const std::vector<float>& landmarks,
                                             float confidenceThreshold = 0.75f) const;

        // ── Stats ──────────────────────────────────────────────────────────────────
        std::vector<std::string> getAllCategories() const;
        std::vector<std::string> getAllPartsOfSpeech() const;

    private:
        bool                                        mReady = false;
        std::vector<WordEntry>                      mEntries;
        std::unordered_map<std::string, int>        mWordIndex;    // word -> index
        std::unordered_map<int,         int>        mIdIndex;      // id   -> index
        std::unordered_map<std::string, std::vector<int>> mCatIndex;   // cat -> indices
        std::unordered_map<std::string, std::vector<int>> mPosIndex;   // pos -> indices

        void buildIndexes();
        bool parseJSON(const std::string& json);
        std::string toLower(const std::string& s) const;
        int  levenshteinDistance(const std::string& a, const std::string& b) const;
        std::string metaphone(const std::string& word) const;  // Double Metaphone
        float cosineSimilarity(const std::vector<float>& a,
                               const std::vector<float>& b) const;
    };

} // namespace specialwords