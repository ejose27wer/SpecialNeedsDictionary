#include "MotionProcessor.h"
#include <cmath>
#include <algorithm>
#include <android/log.h>

#define LOG_TAG "MotionProcessor"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

namespace specialneedsdictionary {

// ─── MotionProcessor ─────────────────────────────────────────────────────────

    MotionProcessor::MotionProcessor() = default;

    HandResult MotionProcessor::process(const std::vector<float>& raw,
                                        float confidence, bool isLeft) {
        HandResult result;
        result.confidence  = confidence;
        result.isLeftHand  = isLeft;

        // Unpack flat float array into Landmark structs
        result.landmarks.reserve(21);
        for (int i = 0; i < 21 && (i * 3 + 2) < static_cast<int>(raw.size()); ++i) {
            result.landmarks.push_back({raw[i*3], raw[i*3+1], raw[i*3+2]});
        }

        // Pad if short
        while (result.landmarks.size() < 21)
            result.landmarks.push_back({0,0,0});

        return result;
    }

    std::vector<Landmark> MotionProcessor::normalize(
            const std::vector<Landmark>& raw) const {
        if (raw.empty()) return raw;
        const Landmark& wrist = raw[WRIST];

        // Compute scale: distance from wrist to middle-finger MCP
        float scale = 1.0f;
        if (raw.size() > MIDDLE_MCP) {
            scale = distance(raw[WRIST], raw[MIDDLE_MCP]);
            if (scale < 1e-6f) scale = 1.0f;
        }

        std::vector<Landmark> out;
        out.reserve(raw.size());
        for (const auto& lm : raw) {
            out.push_back({
                                  (lm.x - wrist.x) / scale,
                                  (lm.y - wrist.y) / scale,
                                  (lm.z - wrist.z) / scale
                          });
        }
        return out;
    }

    std::vector<float> MotionProcessor::extractFeatureVector(
            const std::vector<Landmark>& norm) const {
        // Use (x,y) of all 21 landmarks → 42 floats
        std::vector<float> features;
        features.reserve(42);
        for (const auto& lm : norm) {
            features.push_back(lm.x);
            features.push_back(lm.y);
        }
        return features;
    }

    float MotionProcessor::angleBetween(const Landmark& a,
                                        const Landmark& b,
                                        const Landmark& c) const {
        // Angle at vertex b
        float bax = a.x - b.x, bay = a.y - b.y;
        float bcx = c.x - b.x, bcy = c.y - b.y;
        float dot  = bax*bcx + bay*bcy;
        float magA = std::sqrt(bax*bax + bay*bay);
        float magC = std::sqrt(bcx*bcx + bcy*bcy);
        if (magA * magC < 1e-6f) return 0.0f;
        float cosA = std::clamp(dot / (magA * magC), -1.0f, 1.0f);
        return std::acos(cosA) * 180.0f / M_PI;
    }

    float MotionProcessor::distance(const Landmark& a,
                                    const Landmark& b) const {
        float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
        return std::sqrt(dx*dx + dy*dy + dz*dz);
    }

    std::vector<bool> MotionProcessor::getExtendedFingers(
            const std::vector<Landmark>& lm) const {
        // Returns {thumb, index, middle, ring, pinky}
        std::vector<bool> ext(5, false);
        if (lm.size() < 21) return ext;

        // Thumb: compare tip x vs MCP x (handedness-aware, using y as fallback)
        ext[0] = lm[THUMB_TIP].x > lm[THUMB_IP].x;
        // Other fingers: tip y < pip y means extended (y increases downward in image)
        ext[1] = lm[INDEX_TIP].y  < lm[INDEX_PIP].y;
        ext[2] = lm[MIDDLE_TIP].y < lm[MIDDLE_PIP].y;
        ext[3] = lm[RING_TIP].y   < lm[RING_PIP].y;
        ext[4] = lm[PINKY_TIP].y  < lm[PINKY_PIP].y;
        return ext;
    }

// ─── HandLandmarkAnalyzer ─────────────────────────────────────────────────────

    HandLandmarkAnalyzer::HandLandmarkAnalyzer() {
        initRules();
    }

    void HandLandmarkAnalyzer::initRules() {
        // Rule-based ASL alphabet classifier
        // ext = {thumb, index, middle, ring, pinky}
        mRules = {
                {'A', [](const std::vector<bool>& ext, const HandResult&) {
                    return ext[0] && !ext[1] && !ext[2] && !ext[3] && !ext[4];
                }},
                {'B', [](const std::vector<bool>& ext, const HandResult&) {
                    return !ext[0] && ext[1] && ext[2] && ext[3] && ext[4];
                }},
                {'C', [](const std::vector<bool>& ext, const HandResult& r) {
                    // Curved hand — all fingers partially extended
                    return ext[1] && ext[2] && !ext[3] && !ext[4];
                }},
                {'D', [](const std::vector<bool>& ext, const HandResult&) {
                    return !ext[0] && ext[1] && !ext[2] && !ext[3] && !ext[4];
                }},
                {'E', [](const std::vector<bool>& ext, const HandResult&) {
                    return !ext[0] && !ext[1] && !ext[2] && !ext[3] && !ext[4];
                }},
                {'F', [](const std::vector<bool>& ext, const HandResult&) {
                    return !ext[1] && ext[2] && ext[3] && ext[4];
                }},
                {'G', [](const std::vector<bool>& ext, const HandResult&) {
                    return ext[0] && ext[1] && !ext[2] && !ext[3] && !ext[4];
                }},
                {'I', [](const std::vector<bool>& ext, const HandResult&) {
                    return !ext[0] && !ext[1] && !ext[2] && !ext[3] && ext[4];
                }},
                {'L', [](const std::vector<bool>& ext, const HandResult&) {
                    return ext[0] && ext[1] && !ext[2] && !ext[3] && !ext[4];
                }},
                {'O', [](const std::vector<bool>& ext, const HandResult&) {
                    return !ext[1] && !ext[2] && !ext[3] && !ext[4];
                }},
                {'V', [](const std::vector<bool>& ext, const HandResult&) {
                    return !ext[0] && ext[1] && ext[2] && !ext[3] && !ext[4];
                }},
                {'W', [](const std::vector<bool>& ext, const HandResult&) {
                    return !ext[0] && ext[1] && ext[2] && ext[3] && !ext[4];
                }},
                {'Y', [](const std::vector<bool>& ext, const HandResult&) {
                    return ext[0] && !ext[1] && !ext[2] && !ext[3] && ext[4];
                }},
        };
    }

    std::string HandLandmarkAnalyzer::classify(const HandResult& result) const {
        MotionProcessor mp;
        auto norm = mp.normalize(result.landmarks);
        auto ext  = mp.getExtendedFingers(norm);

        for (const auto& rule : mRules) {
            if (rule.predicate(ext, result)) {
                return std::string(1, rule.letter);
            }
        }
        return "?";
    }

    std::vector<std::pair<char, float>> HandLandmarkAnalyzer::rankLetters(
            const HandResult& result) const {
        MotionProcessor mp;
        auto norm = mp.normalize(result.landmarks);
        auto ext  = mp.getExtendedFingers(norm);

        std::vector<std::pair<char, float>> scores;
        for (const auto& rule : mRules) {
            float s = rule.predicate(ext, result) ? 0.9f : 0.1f;
            scores.push_back({rule.letter, s});
        }
        std::sort(scores.begin(), scores.end(),
                  [](const auto& a, const auto& b){ return a.second > b.second; });
        return scores;
    }

} // namespace specialneedsdictionary