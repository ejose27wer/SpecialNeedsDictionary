#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <unordered_map>

namespace specialneedsdictionary {

/**
 * Braille dot encoding:
 *   Each Braille cell has 6 dots arranged in a 2-column, 3-row grid:
 *       Col1  Col2
 *  Row1:  1     2
 *  Row2:  3     4
 *  Row3:  5     6
 *
 *  A uint8_t cell uses bits 0-5 for dots 1-6.
 *  Bit 0 = dot 1, bit 1 = dot 2, ... bit 5 = dot 6.
 */
    class BrailleTranslator {
    public:
        BrailleTranslator();

        // Grade 1: letter-by-letter encoding
        std::vector<uint8_t> toGrade1(const std::string& text) const;

        // Grade 2: contracted braille (common contractions)
        std::vector<uint8_t> toGrade2(const std::string& text) const;

        // Convert cell bitmask to Unicode Braille character (U+2800–U+28FF)
        static char32_t cellToUnicode(uint8_t cell);

        // Convert cell to human-readable dot string e.g. "1-2-4"
        static std::string cellToDotString(uint8_t cell);

        // Full word -> unicode braille string
        std::string toUnicodeBraille(const std::string& text,
                                     bool grade2 = false) const;

        // Get dot pattern for a single ASCII character
        uint8_t charToCell(char c) const;

    private:
        std::unordered_map<char, uint8_t>        mGrade1Map;
        std::unordered_map<std::string, uint8_t> mGrade2Map;  // contractions

        void initGrade1();
        void initGrade2();
    };

} // namespace specialwords