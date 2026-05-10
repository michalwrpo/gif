#include "lzw.hpp"

#include "gif_exception.hpp"

#include <cstdint>
#include <stdexcept>
#include <vector>

std::vector<uint8_t> decode_lzw(const std::vector<char>& data, uint8_t colorBits) {
    const uint16_t colors { static_cast<uint16_t>(1 << colorBits) };
    const uint16_t clearCode { colors };
    const uint16_t endCode { static_cast<uint16_t>(colors + 1) };

    std::vector<std::vector<uint8_t>> map(colors + 2);
    for (uint16_t i { 0 }; i < colors; ++i) {
        map[i] = { static_cast<uint8_t>(i) };
    }

    uint16_t currentCodeLen { static_cast<uint16_t>(colorBits + 1) };

    map[clearCode] = { 0 };
    map[endCode] = { 0 };

    size_t currentByte{ 0 };
    char byte { data[0] };
    uint8_t bitIdx { 0 };

    std::vector<uint8_t> newEntry{};

    std::vector<uint8_t> result{};

    while (true) {
        size_t code{};
        uint16_t codeIdx{ 0 };
        for (uint8_t i { 0 }; i < currentCodeLen; ++i) {
            if (bitIdx == 8) {
                if (currentByte == data.size()) {
                    throw new GIFException("No end code found.");
                }

                bitIdx = 0;
                byte = data[++currentByte];
            }

            code |= static_cast<size_t>(((byte >> bitIdx++) & 1) << codeIdx++);
        }
        
        if (code == endCode) {
            return result;
        }

        if (code == clearCode) {
            size_t size = map.size();
            for (size_t i = colors + 2; i < size; ++i) map.pop_back();
            newEntry.clear();
            currentCodeLen = colorBits + 1;
            continue;
        }

        if (code > map.size()) {
            throw new GIFException("Unknown code encountered.");
        }
            
        std::vector<uint8_t> values{};

        if (code == map.size()) {
            if (newEntry.size() == 0) {
                throw new GIFException("Unknown code encountered.");
            }
            
            newEntry.push_back(newEntry[0]);
            map.push_back(newEntry);
            values = map[code];
        } else {
            values = map[code];

            if (newEntry.size() > 0) {
                newEntry.push_back(values[0]);
                map.push_back(newEntry);
            }
        }

        if (map.size() >= (1 << currentCodeLen)) ++currentCodeLen;

        newEntry = values;

        for (auto x : values) {
            result.push_back(x);
        }
    }
}