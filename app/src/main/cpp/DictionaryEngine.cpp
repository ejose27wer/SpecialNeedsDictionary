#include "DictionaryEngine.h"
#include <android/log.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>
#include <numeric>

#define LOG_TAG "DictionaryEngine"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace specialneedsdictionary {

// ─── Simple JSON parser helpers ──────────────────────────────────────────────
    static std::string extractStr(const std::string& json,
                                  const std::string& key) {
        std::string needle = "\"" + key + "\":\"";
        auto pos = json.find(needle);
        if (pos == std::string::npos) return {};
        pos += needle.size();
        auto end = json.find('"', pos);
        if (end == std::string::npos) return {};
        return json.substr(pos, end - pos);
    }

    static std::vector<std::string> extractArray(const std::string& json,
                                                 const std::string& key) {
        std::vector<std::string> result;
        std::string needle = "\"" + key + "\":[";
        auto pos = json.find(needle);
        if (pos == std::string::npos) return result;
        pos += needle.size();
        auto end = json.find(']', pos);
        if (end == std::string::npos) return result;
        std::string block = json.substr(pos, end - pos);
        std::stringstream ss(block);
        std::string token;
        while (std::getline(ss, token, ',')) {
            // Strip quotes and whitespace
            token.erase(remove_if(token.begin(), token.end(),
                                  [](char c){ return c == '"' || c == ' '; }),
                        token.end());
            if (!token.empty()) result.push_back(token);
        }
        return result;
    }

// ─── Constructor / Destructor ─────────────────────────────────────────────────
    DictionaryEngine::DictionaryEngine() = default;
    DictionaryEngine::~DictionaryEngine() = default;

// ─── Initialize ───────────────────────────────────────────────────────────────
    bool DictionaryEngine::initialize(const std::string& jsonData) {
        LOGI("Initializing dictionary engine...");
        if (jsonData.empty()) {
            LOGE("Empty JSON data provided");
            return false;
        }
        if (!parseJSON(jsonData)) {
            LOGE("Failed to parse dictionary JSON");
            return false;
        }
        buildIndexes();
        mReady = true;
        LOGI("Dictionary ready: %d words loaded", wordCount());
        return true;
    }

// ─── JSON parser ──────────────────────────────────────────────────────────────
    bool DictionaryEngine::parseJSON(const std::string& json) {
        // Find the "words" array
        std::string arrayKey = "\"words\":[";
        auto arrPos = json.find(arrayKey);
        if (arrPos == std::string::npos) {
            // Try root-level array
            arrPos = json.find('[');
            if (arrPos == std::string::npos) return false;
        } else {
            arrPos += arrayKey.size() - 1;
        }

        // Parse each object { ... }
        int depth = 0;
        size_t objStart = std::string::npos;
        int idCounter = 1;

        for (size_t i = arrPos; i < json.size(); ++i) {
            char c = json[i];
            if (c == '{') {
                if (depth == 0) objStart = i;
                ++depth;
            } else if (c == '}') {
                --depth;
                if (depth == 0 && objStart != std::string::npos) {
                    std::string obj = json.substr(objStart, i - objStart + 1);
                    WordEntry entry;
                    entry.id              = idCounter++;
                    entry.word            = extractStr(obj, "word");
                    entry.phonetic        = extractStr(obj, "phonetic");
                    entry.partOfSpeech    = extractStr(obj, "pos");
                    entry.category        = extractStr(obj, "category");
                    entry.definition      = extractStr(obj, "definition");
                    entry.exampleSentence = extractStr(obj, "example");
                    entry.aslDescription  = extractStr(obj, "asl_desc");
                    entry.aslVideoPath    = extractStr(obj, "asl_video");
                    entry.aslHandshape    = extractStr(obj, "asl_handshape");
                    entry.motionDescription = extractStr(obj, "motion");
                    entry.brailleGrade1   = extractStr(obj, "braille_g1");
                    entry.ttsText         = entry.definition;
                    entry.synonyms        = extractArray(obj, "synonyms");

                    if (!entry.word.empty()) {
                        mEntries.push_back(std::move(entry));
                    }
                    objStart = std::string::npos;
                }
            }
        }
        return !mEntries.empty();
    }

// ─── Build indexes ────────────────────────────────────────────────────────────
    void DictionaryEngine::buildIndexes() {
        mWordIndex.clear();
        mIdIndex.clear();
        mCatIndex.clear();
        mPosIndex.clear();

        for (int i = 0; i < static_cast<int>(mEntries.size()); ++i) {
            const auto& e = mEntries[i];
            mWordIndex[toLower(e.word)] = i;
            mIdIndex[e.id]              = i;
            if (!e.category.empty())     mCatIndex[e.category].push_back(i);
            if (!e.partOfSpeech.empty()) mPosIndex[e.partOfSpeech].push_back(i);
        }
        LOGI("Indexes built: %zu words, %zu categories, %zu pos",
             mWordIndex.size(), mCatIndex.size(), mPosIndex.size());
    }

// ─── toLower ─────────────────────────────────────────────────────────────────
    std::string DictionaryEngine::toLower(const std::string& s) const {
        std::string r = s;
        std::transform(r.begin(), r.end(), r.begin(),
                       [](unsigned char c){ return std::tolower(c); });
        return r;
    }

// ─── Exact lookup ────────────────────────────────────────────────────────────
    const WordEntry* DictionaryEngine::findExact(const std::string& word) const {
        auto it = mWordIndex.find(toLower(word));
        if (it == mWordIndex.end()) return nullptr;
        return &mEntries[it->second];
    }

    const WordEntry* DictionaryEngine::findById(int id) const {
        auto it = mIdIndex.find(id);
        if (it == mIdIndex.end()) return nullptr;
        return &mEntries[it->second];
    }

// ─── Prefix search ───────────────────────────────────────────────────────────
    std::vector<WordEntry> DictionaryEngine::searchByPrefix(
            const std::string& prefix, int maxResults) const {
        std::vector<WordEntry> results;
        std::string lp = toLower(prefix);
        for (const auto& e : mEntries) {
            if (toLower(e.word).substr(0, lp.size()) == lp) {
                results.push_back(e);
                if (static_cast<int>(results.size()) >= maxResults) break;
            }
        }
        return results;
    }

// ─── Full-text search ─────────────────────────────────────────────────────────
    std::vector<WordEntry> DictionaryEngine::searchFullText(
            const std::string& query, int maxResults) const {
        std::vector<std::pair<int, WordEntry>> scored; // score, entry
        std::string lq = toLower(query);

        for (const auto& e : mEntries) {
            int score = 0;
            std::string lw  = toLower(e.word);
            std::string ld  = toLower(e.definition);
            std::string lex = toLower(e.exampleSentence);

            if (lw == lq)                                    score += 100; // exact
            else if (lw.find(lq) == 0)                       score += 60;  // prefix
            else if (lw.find(lq) != std::string::npos)       score += 40;  // contains
            if (ld.find(lq) != std::string::npos)            score += 20;
            if (lex.find(lq) != std::string::npos)           score += 10;
            for (const auto& syn : e.synonyms) {
                if (toLower(syn).find(lq) != std::string::npos) score += 15;
            }
            if (score > 0) scored.push_back({score, e});
        }

        // Sort descending by score
        std::sort(scored.begin(), scored.end(),
                  [](const auto& a, const auto& b){ return a.first > b.first; });

        std::vector<WordEntry> results;
        for (int i = 0; i < std::min((int)scored.size(), maxResults); ++i)
            results.push_back(scored[i].second);
        return results;
    }

// ─── Category filter ──────────────────────────────────────────────────────────
    std::vector<WordEntry> DictionaryEngine::filterByCategory(
            const std::string& category) const {
        std::vector<WordEntry> results;
        auto it = mCatIndex.find(category);
        if (it == mCatIndex.end()) return results;
        for (int idx : it->second) results.push_back(mEntries[idx]);
        return results;
    }

// ─── POS filter ───────────────────────────────────────────────────────────────
    std::vector<WordEntry> DictionaryEngine::filterByPartOfSpeech(
            const std::string& pos) const {
        std::vector<WordEntry> results;
        auto it = mPosIndex.find(pos);
        if (it == mPosIndex.end()) return results;
        for (int idx : it->second) results.push_back(mEntries[idx]);
        return results;
    }

// ─── Levenshtein distance ─────────────────────────────────────────────────────
    int DictionaryEngine::levenshteinDistance(const std::string& a,
                                              const std::string& b) const {
        int n = static_cast<int>(a.size());
        int m = static_cast<int>(b.size());
        std::vector<std::vector<int>> dp(n+1, std::vector<int>(m+1, 0));
        for (int i = 0; i <= n; ++i) dp[i][0] = i;
        for (int j = 0; j <= m; ++j) dp[0][j] = j;
        for (int i = 1; i <= n; ++i)
            for (int j = 1; j <= m; ++j)
                dp[i][j] = (a[i-1] == b[j-1])
                           ? dp[i-1][j-1]
                           : 1 + std::min({dp[i-1][j], dp[i][j-1], dp[i-1][j-1]});
        return dp[n][m];
    }

// ─── Fuzzy search ─────────────────────────────────────────────────────────────
    std::vector<WordEntry> DictionaryEngine::fuzzySearch(
            const std::string& query, int maxResults) const {
        std::vector<std::pair<int, WordEntry>> candidates;
        std::string lq = toLower(query);
        int threshold = std::max(1, static_cast<int>(lq.size()) / 3);

        for (const auto& e : mEntries) {
            int dist = levenshteinDistance(lq, toLower(e.word));
            if (dist <= threshold)
                candidates.push_back({dist, e});
        }
        std::sort(candidates.begin(), candidates.end(),
                  [](const auto& a, const auto& b){ return a.first < b.first; });
        std::vector<WordEntry> results;
        for (int i = 0; i < std::min((int)candidates.size(), maxResults); ++i)
            results.push_back(candidates[i].second);
        return results;
    }

// ─── Phonetic search (simplified Soundex) ────────────────────────────────────
    std::string DictionaryEngine::metaphone(const std::string& word) const {
        // Simplified Soundex for demo purposes
        if (word.empty()) return "";
        std::string code(1, std::toupper(word[0]));
        static const char table[] = "01230120022455012623010202";
        char prev = '0';
        for (size_t i = 1; i < word.size() && code.size() < 4; ++i) {
            char c = std::tolower(word[i]);
            if (c < 'a' || c > 'z') continue;
            char cur = table[c - 'a'];
            if (cur != '0' && cur != prev) code += cur;
            prev = cur;
        }
        while (code.size() < 4) code += '0';
        return code;
    }

    std::vector<WordEntry> DictionaryEngine::phoneticSearch(
            const std::string& soundalike, int maxResults) const {
        std::string targetCode = metaphone(soundalike);
        std::vector<WordEntry> results;
        for (const auto& e : mEntries) {
            if (metaphone(e.word) == targetCode) {
                results.push_back(e);
                if (static_cast<int>(results.size()) >= maxResults) break;
            }
        }
        return results;
    }

// ─── ASL landmark matching (cosine similarity) ───────────────────────────────
    float DictionaryEngine::cosineSimilarity(const std::vector<float>& a,
                                             const std::vector<float>& b) const {
        if (a.size() != b.size() || a.empty()) return 0.0f;
        float dot = 0, na = 0, nb = 0;
        for (size_t i = 0; i < a.size(); ++i) {
            dot += a[i] * b[i];
            na  += a[i] * a[i];
            nb  += b[i] * b[i];
        }
        if (na == 0 || nb == 0) return 0.0f;
        return dot / (std::sqrt(na) * std::sqrt(nb));
    }

    const WordEntry* DictionaryEngine::matchByASLLandmarks(
            const std::vector<float>& landmarks, float threshold) const {
        const WordEntry* best = nullptr;
        float bestScore = -1.0f;
        for (const auto& e : mEntries) {
            if (e.aslLandmarks.empty()) continue;
            float score = cosineSimilarity(landmarks, e.aslLandmarks);
            if (score > bestScore && score >= threshold) {
                bestScore = score;
                best = &e;
            }
        }
        return best;
    }

// ─── Metadata helpers ─────────────────────────────────────────────────────────
    std::vector<std::string> DictionaryEngine::getAllCategories() const {
        std::vector<std::string> cats;
        cats.reserve(mCatIndex.size());
        for (const auto& kv : mCatIndex) cats.push_back(kv.first);
        std::sort(cats.begin(), cats.end());
        return cats;
    }

    std::vector<std::string> DictionaryEngine::getAllPartsOfSpeech() const {
        std::vector<std::string> pos;
        pos.reserve(mPosIndex.size());
        for (const auto& kv : mPosIndex) pos.push_back(kv.first);
        std::sort(pos.begin(), pos.end());
        return pos;
    }

} // namespace specialwords