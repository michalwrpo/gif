#include "color.hpp"

std::ostream& operator<<(std::ostream& out, const Color& c) {
    return out << "(" << static_cast<int>(c.r) 
                << ", " << static_cast<int>(c.g) 
                << ", " << static_cast<int>(c.b) << ")";
}