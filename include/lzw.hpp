#ifndef LZW_HPP
#define LZW_HPP

#include <cstdint>
#include <vector>

std::vector<uint8_t> decode_lzw(const std::vector<char>& data, uint8_t startingBitLen);

#endif // LZW_HPP