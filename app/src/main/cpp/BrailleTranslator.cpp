#include "BrailleTranslator.h"
#include <cctype>
#include <sstream>
#include <android/log.h>

#define LOG_TAG "BrailleTranslator"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

namespace specialneedsdictionary {

// Dot bit positions: bit0=dot1, bit1=dot2, bit2=dot3, bit3=dot4, bit4=dot5, bit5=dot6
// Braille cell visual:
//   dot1(bit0)  dot2(bit1)
//   dot3(bit2)  dot4(bit3)
//   dot5(bit4)  dot6(bit5)

    BrailleTranslator::BrailleTranslator() {
        initGrade1();
        initGrade2();
    }

    void BrailleTranslator::initGrade1() {
        // Standard NABCC (North American Braille Computer Code) Grade 1
        // Each value is a bitmask: bit0=dot1 ... bit5=dot6
        mGrade1Map = {
                // Lowercase letters
                {'a', 0b000001},  // dot 1
                {'b', 0b000101},  // dots 1,3
                {'c', 0b000011},  // dots 1,2
                {'d', 0b011011},  // dots 1,2,4,5   -- Wait, standard:
                // Correct UEB Grade 1 dot encodings:
                // a=1, b=12, c=14, d=145, e=15, f=124, g=1245, h=125, i=24, j=245
                // k=13, l=123, m=134, n=1345, o=135, p=1234, q=12345, r=1235, s=234, t=2345
                // u=136, v=1236, w=2456, x=1346, y=13456, z=1356
        };
        // Re-init with correct UEB encodings
        // Bit mask: bit(dot-1) so dot1=bit0, dot2=bit1, dot3=bit2, dot4=bit3, dot5=bit4, dot6=bit5
        auto d = [](std::initializer_list<int> dots) -> uint8_t {
            uint8_t cell = 0;
            for (int dot : dots) cell |= (1 << (dot - 1));
            return cell;
        };

        mGrade1Map['a'] = d({1});
        mGrade1Map['b'] = d({1,2});
        mGrade1Map['c'] = d({1,4});
        mGrade1Map['d'] = d({1,4,5});
        mGrade1Map['e'] = d({1,5});
        mGrade1Map['f'] = d({1,2,4});
        mGrade1Map['g'] = d({1,2,4,5});
        mGrade1Map['h'] = d({1,2,5});
        mGrade1Map['i'] = d({2,4});
        mGrade1Map['j'] = d({2,4,5});
        mGrade1Map['k'] = d({1,3});
        mGrade1Map['l'] = d({1,2,3});
        mGrade1Map['m'] = d({1,3,4});
        mGrade1Map['n'] = d({1,3,4,5});
        mGrade1Map['o'] = d({1,3,5});
        mGrade1Map['p'] = d({1,2,3,4});
        mGrade1Map['q'] = d({1,2,3,4,5});
        mGrade1Map['r'] = d({1,2,3,5});
        mGrade1Map['s'] = d({2,3,4});
        mGrade1Map['t'] = d({2,3,4,5});
        mGrade1Map['u'] = d({1,3,6});
        mGrade1Map['v'] = d({1,2,3,6});
        mGrade1Map['w'] = d({2,4,5,6});
        mGrade1Map['x'] = d({1,3,4,6});
        mGrade1Map['y'] = d({1,3,4,5,6});
        mGrade1Map['z'] = d({1,3,5,6});

        // Numbers (preceded by number indicator d({3,4,5,6}))
        mGrade1Map['1'] = d({1});
        mGrade1Map['2'] = d({1,2});
        mGrade1Map['3'] = d({1,4});
        mGrade1Map['4'] = d({1,4,5});
        mGrade1Map['5'] = d({1,5});
        mGrade1Map['6'] = d({1,2,4});
        mGrade1Map['7'] = d({1,2,4,5});
        mGrade1Map['8'] = d({1,2,5});
        mGrade1Map['9'] = d({2,4});
        mGrade1Map['0'] = d({2,4,5});

        // Punctuation
        mGrade1Map[','] = d({2});
        mGrade1Map[';'] = d({2,3});
        mGrade1Map[':'] = d({2,5});
        mGrade1Map['.'] = d({2,5,6});
        mGrade1Map['!'] = d({2,3,5});
        mGrade1Map['?'] = d({2,3,6});
        mGrade1Map[' '] = 0x00;  // Empty cell = space

        LOGI("Grade 1 initialized: %zu characters", mGrade1Map.size());
    }

    void BrailleTranslator::initGrade2() {
        // Common Grade 2 UEB contractions
        auto d = [](std::initializer_list<int> dots) -> uint8_t {
            uint8_t cell = 0;
            for (int dot : dots) cell |= (1 << (dot - 1));
            return cell;
        };
        // Whole-word contractions (single-cell)
        mGrade2Map["and"]  = d({1,2,3,4,6});
        mGrade2Map["for"]  = d({1,2,3,4,5,6});
        mGrade2Map["of"]   = d({1,2,3,5,6});
        mGrade2Map["the"]  = d({2,3,4,6});
        mGrade2Map["with"] = d({2,3,4,5,6});
        mGrade2Map["in"]   = d({3,5});
        mGrade2Map["a"]    = d({1});
        mGrade2Map["i"]    = d({2,4});

        LOGI("Grade 2 initialized: %zu contractions", mGrade2Map.size());
    }

    uint8_t BrailleTranslator::charToCell(char c) const {
        char lc = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        auto it = mGrade1Map.find(lc);
        return (it != mGrade1Map.end()) ? it->second : 0x00;
    }

    std::vector<uint8_t> BrailleTranslator::toGrade1(const std::string& text) const {
        std::vector<uint8_t> cells;
        cells.reserve(text.size());
        for (char c : text) {
            cells.push_back(charToCell(c));
        }
        return cells;
    }

    std::vector<uint8_t> BrailleTranslator::toGrade2(const std::string& text) const {
        std::vector<uint8_t> cells;
        std::string lower = text;
        for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

        size_t i = 0;
        while (i < lower.size()) {
            bool contracted = false;
            // Try longest contraction first (up to 6 chars)
            for (int len = std::min((int)lower.size() - (int)i, 6); len >= 2; --len) {
                std::string sub = lower.substr(i, len);
                auto it = mGrade2Map.find(sub);
                if (it != mGrade2Map.end()) {
                    cells.push_back(it->second);
                    i += len;
                    contracted = true;
                    break;
                }
            }
            if (!contracted) {
                cells.push_back(charToCell(lower[i]));
                ++i;
            }
        }
        return cells;
    }

// Unicode Braille block starts at U+2800
// Bit remapping: Unicode uses  bit0=dot1, bit1=dot2, bit2=dot3, bit3=dot4,
//                              bit4=dot5, bit5=dot6, bit6=dot7, bit7=dot8
// Our encoding already matches this mapping.
    char32_t BrailleTranslator::cellToUnicode(uint8_t cell) {
        return static_cast<char32_t>(0x2800 + cell);
    }

    std::string BrailleTranslator::cellToDotString(uint8_t cell) {
        std::string result;
        for (int dot = 1; dot <= 6; ++dot) {
            if (cell & (1 << (dot - 1))) {
                if (!result.empty()) result += '-';
                result += std::to_string(dot);
            }
        }
        return result.empty() ? "0" : result;
    }

    std::string BrailleTranslator::toUnicodeBraille(const std::string& text,
                                                    bool grade2) const {
        auto cells = grade2 ? toGrade2(text) : toGrade1(text);
        // Convert to UTF-8 encoded unicode braille
        std::string result;
        result.reserve(cells.size() * 3);
        for (uint8_t cell : cells) {
            char32_t cp = cellToUnicode(cell);
            // Encode as UTF-8 (U+2800–U+28FF are 3-byte sequences)
            result += static_cast<char>(0xE0 | (cp >> 12));
            result += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            result += static_cast<char>(0x80 | (cp & 0x3F));
        }
        return result;
    }

} // namespace specialwords