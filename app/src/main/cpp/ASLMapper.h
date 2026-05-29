#pragma once
#include <string>
#include <unordered_map>
#include <vector>

namespace specialneedsdictionary {

/** Maps ASL handshape codes to display metadata and animation sequences */
    class ASLMapper {
    public:
        struct HandshapeInfo {
            std::string code;          // e.g. "A", "B", "OPEN_B", "CLAW"
            std::string displayName;   // e.g. "A-hand", "Flat B-hand"
            std::string description;   // Full sign description
            std::string svgPath;       // Asset path to SVG hand illustration
            std::string animationJson; // Lottie animation JSON path
            std::vector<float> referenceLandmarks; // 42 floats (x,y * 21)
        };

        ASLMapper();

        const HandshapeInfo* getHandshape(const std::string& code) const;
        std::string getSignDescription(const std::string& word) const;
        std::string getVideoAssetPath(const std::string& word) const;

        /** Returns sequence of handshapes for fingerspelling a word */
        std::vector<HandshapeInfo> fingerspell(const std::string& word) const;

    private:
        std::unordered_map<std::string, HandshapeInfo>  mHandshapes;
        std::unordered_map<std::string, std::string>    mWordSigns; // word->handshape code
        std::unordered_map<std::string, std::string>    mWordVideos;

        void initHandshapes();
        void initWordSigns();
    };

} // namespace specialwords