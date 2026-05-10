#ifndef COLOR_HPP
#define COLOR_HPP

#include <cstdint>
#include <iostream>

struct Color {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

std::ostream& operator<<(std::ostream& out, const Color& c);


#endif // COLOR_HPP