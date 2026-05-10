#ifndef GIF_FLAGS_HPP
#define GIF_FLAGS_HPP

#include <cstdint>

namespace GIFMasks {
    namespace LSD {
        enum class MASK {
            GCOLTAB = 0x80,
            COLRES  = 0x70,
            SORTED  = 0x08,
            GCTSIZE = 0x07,
        };

        bool hasGlobalColorTab(uint8_t flags);
        uint8_t colorResolution(uint8_t flags);
        bool isGCTSorted(uint8_t flags);
        uint16_t GCTSize(uint8_t flags);
    } // namespace LSD 

    namespace Image {
        enum class MASK {
            LCOLTAB   = 0x80,
            INTERLACE = 0x40,
            SORTED    = 0x20,
            RESERVED  = 0x18,
            LCTSIZE   = 0x07,
        };

        bool hasLocalColorTable(uint8_t flags);
        bool isInterlaced(uint8_t flags);
        bool isLCTSorted(uint8_t flags);
        uint16_t LCTSize(uint8_t flags);
    } // namespace Image
    
    namespace GCont {
        enum class MASK {
            RESERVED    = 0xE0,
            DISPOSAL    = 0x1C,
            USERINPUT   = 0x02,
            TRANSPARENT = 0x01,
        };

        uint8_t disposalMethod(uint8_t flags);
        bool needsUserInput(uint8_t flags);
        bool isTransparent(uint8_t flags);
    } // namespace GCont
} // namespace GIFMasks



#endif // GIF_FLAGS_HPP