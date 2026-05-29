#include "ASLMapper.h"
#include <cctype>
#include <algorithm>

namespace specialneedsdictionary {

    ASLMapper::ASLMapper() {
        initHandshapes();
        initWordSigns();
    }

    void ASLMapper::initHandshapes() {
        // Define all 26 ASL alphabet handshapes + common sign handshapes
        auto add = [&](const std::string& code, const std::string& name,
                       const std::string& desc, const std::string& svg) {
            HandshapeInfo info;
            info.code        = code;
            info.displayName = name;
            info.description = desc;
            info.svgPath     = "asl/" + svg;
            info.animationJson = "asl/anim_" + code + ".json";
            mHandshapes[code] = info;
        };

        add("A",  "A-hand",     "Fist with thumb resting on side",                    "hand_a.svg");
        add("B",  "B-hand",     "Flat hand, fingers together pointing up",            "hand_b.svg");
        add("C",  "C-hand",     "Curved hand forming letter C",                       "hand_c.svg");
        add("D",  "D-hand",     "Index up, others curved touching thumb",             "hand_d.svg");
        add("E",  "E-hand",     "All fingers bent, thumb tucked",                     "hand_e.svg");
        add("F",  "F-hand",     "Index and thumb touch, others extended",             "hand_f.svg");
        add("G",  "G-hand",     "Index and thumb point sideways",                     "hand_g.svg");
        add("H",  "H-hand",     "Index and middle point sideways together",           "hand_h.svg");
        add("I",  "I-hand",     "Pinky extended, others closed",                      "hand_i.svg");
        add("J",  "J-hand",     "Pinky traces letter J in air",                       "hand_j.svg");
        add("K",  "K-hand",     "Index and middle up, thumb between",                 "hand_k.svg");
        add("L",  "L-hand",     "Index up, thumb out forming L",                      "hand_l.svg");
        add("M",  "M-hand",     "Three fingers over thumb",                           "hand_m.svg");
        add("N",  "N-hand",     "Two fingers over thumb",                             "hand_n.svg");
        add("O",  "O-hand",     "Fingers and thumb form O shape",                     "hand_o.svg");
        add("P",  "P-hand",     "K-hand pointing downward",                           "hand_p.svg");
        add("Q",  "Q-hand",     "G-hand pointing downward",                           "hand_q.svg");
        add("R",  "R-hand",     "Index and middle crossed",                           "hand_r.svg");
        add("S",  "S-hand",     "Fist with thumb over fingers",                       "hand_s.svg");
        add("T",  "T-hand",     "Thumb between index and middle",                     "hand_t.svg");
        add("U",  "U-hand",     "Index and middle up together",                       "hand_u.svg");
        add("V",  "V-hand",     "Index and middle up in V shape",                     "hand_v.svg");
        add("W",  "W-hand",     "Index, middle, ring extended",                       "hand_w.svg");
        add("X",  "X-hand",     "Index hooked/crooked",                               "hand_x.svg");
        add("Y",  "Y-hand",     "Thumb and pinky extended",                           "hand_y.svg");
        add("Z",  "Z-hand",     "Index traces Z in air",                              "hand_z.svg");

        // Common sign-specific handshapes
        add("OPEN_5", "5-hand",   "All fingers spread open",                          "hand_5.svg");
        add("CLAP",   "Flat-O",   "Flat open hand clapping motion",                   "hand_clap.svg");
        add("HOOK_X", "Hooked X", "Both index fingers interlocked",                   "hand_hookx.svg");
    }

    void ASLMapper::initWordSigns() {
        // Maps dictionary words to their primary ASL handshape code
        mWordSigns = {
                {"apple",   "X"},    // twist X at cheek
                {"happy",   "B"},    // flat B brushing chest
                {"sad",     "OPEN_5"},
                {"love",    "A"},    // crossed A-hands on chest
                {"family",  "F"},    // F-hands circle
                {"friend",  "X"},    // hooked X fingers
                {"school",  "CLAP"}, // clap motion
                {"water",   "W"},    // W taps chin
                {"dog",     "OPEN_5"},
                {"run",     "HOOK_X"},
                {"help",    "A"},
                {"blue",    "B"},
                {"red",     "G"},
                {"one",     "D"},
                {"five",    "OPEN_5"},
        };

        // Video asset paths
        mWordVideos = {
                {"apple",   "videos/asl_apple.mp4"},
                {"happy",   "videos/asl_happy.mp4"},
                {"sad",     "videos/asl_sad.mp4"},
                {"love",    "videos/asl_love.mp4"},
                {"family",  "videos/asl_family.mp4"},
                {"friend",  "videos/asl_friend.mp4"},
                {"school",  "videos/asl_school.mp4"},
                {"water",   "videos/asl_water.mp4"},
                {"dog",     "videos/asl_dog.mp4"},
                {"run",     "videos/asl_run.mp4"},
                {"help",    "videos/asl_help.mp4"},
        };
    }

    const ASLMapper::HandshapeInfo* ASLMapper::getHandshape(
            const std::string& code) const {
        auto it = mHandshapes.find(code);
        return (it != mHandshapes.end()) ? &it->second : nullptr;
    }

    std::string ASLMapper::getSignDescription(const std::string& word) const {
        std::string lw = word;
        std::transform(lw.begin(), lw.end(), lw.begin(), ::tolower);
        auto it = mWordSigns.find(lw);
        if (it == mWordSigns.end()) return "Fingerspell: " + word;
        auto hs = getHandshape(it->second);
        return hs ? hs->description : "See video demonstration";
    }

    std::string ASLMapper::getVideoAssetPath(const std::string& word) const {
        std::string lw = word;
        std::transform(lw.begin(), lw.end(), lw.begin(), ::tolower);
        auto it = mWordVideos.find(lw);
        return (it != mWordVideos.end()) ? it->second : "";
    }

    std::vector<ASLMapper::HandshapeInfo> ASLMapper::fingerspell(
            const std::string& word) const {
        std::vector<HandshapeInfo> seq;
        for (char c : word) {
            char uc = static_cast<char>(std::toupper(c));
            std::string code(1, uc);
            auto it = mHandshapes.find(code);
            if (it != mHandshapes.end()) {
                seq.push_back(it->second);
            }
        }
        return seq;
    }

} // namespace specialwords