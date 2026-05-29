#pragma once
#include <vector>
#include <string>
#include <functional>

namespace specialneedsdictionary {

/** 3D point from MediaPipe hand landmark detection */
struct Landmark {
    float x, y, z;
};

/** Full hand result: 21 landmarks + confidence */
struct HandResult {
    std::vector<Landmark> landmarks;  // 21 points
    float                 confidence;
    bool                  isLeftHand;
    std::string           dominantGesture; // classified gesture name
};

/**
 * Processes raw MediaPipe landmark data from the Android camera pipeline.
 * Normalises coordinates, computes derived features (angles, distances),
 * and classifies gestures for ASL letter/word matching.
 */
class MotionProcessor {
public:
    MotionProcessor();

    // Feed raw landmarks from MediaPipe (63 floats: x,y,z * 21)
    HandResult process(const std::vector<float>& rawLandmarks,
                       float confidence,
                       bool isLeftHand = false);

    // Normalise landmarks relative to wrist (landmark 0)
    std::vector<Landmark> normalize(const std::vector<Landmark>& raw) const;

    // Extract 21-float feature vector for cosine similarity matching
    std::vector<float> extractFeatureVector(
            const std::vector<Landmark>& normalized) const;

    // Compute angle between three landmarks (degrees)
    float angleBetween(const Landmark& a,
                       const Landmark& b,
                       const Landmark& c) const;

    // Euclidean distance between two landmarks
    float distance(const Landmark& a, const Landmark& b) const;

    // Detect if finger is extended (returns bool per finger: thumb,index,middle,ring,pinky)
    std::vector<bool> getExtendedFingers(
            const std::vector<Landmark>& landmarks) const;

private:
    // Landmark indices for MediaPipe hand model
    static constexpr int WRIST           = 0;
    static constexpr int THUMB_CMC       = 1;
    static constexpr int THUMB_MCP       = 2;
    static constexpr int THUMB_IP        = 3;
    static constexpr int THUMB_TIP       = 4;
    static constexpr int INDEX_MCP       = 5;
    static constexpr int INDEX_PIP       = 6;
    static constexpr int INDEX_DIP       = 7;
    static constexpr int INDEX_TIP       = 8;
    static constexpr int MIDDLE_MCP      = 9;
    static constexpr int MIDDLE_PIP      = 10;
    static constexpr int MIDDLE_DIP      = 11;
    static constexpr int MIDDLE_TIP      = 12;
    static constexpr int RING_MCP        = 13;
    static constexpr int RING_PIP        = 14;
    static constexpr int RING_DIP        = 15;
    static constexpr int RING_TIP        = 16;
    static constexpr int PINKY_MCP       = 17;
    static constexpr int PINKY_PIP       = 18;
    static constexpr int PINKY_DIP       = 19;
    static constexpr int PINKY_TIP       = 20;
};

/**
 * Classifies a processed HandResult into ASL gestures / alphabet letters.
 */
class HandLandmarkAnalyzer {
public:
    HandLandmarkAnalyzer();

    // Returns the most likely ASL letter ('A'-'Z') or gesture name
    std::string classify(const HandResult& result) const;

    // Returns confidence for each letter in the ASL alphabet
    std::vector<std::pair<char, float>> rankLetters(
            const HandResult& result) const;

private:
    struct LetterRule {
        char letter;
        std::function<bool(const std::vector<bool>&,
                           const HandResult&)> predicate;
    };
    std::vector<LetterRule> mRules;
    void initRules();
};

} // namespace specialwords