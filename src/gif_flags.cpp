#include "gif_flags.hpp"

namespace GIFMasks {
    namespace LSD {
        bool hasGlobalColorTab(uint8_t flags) {
            return static_cast<bool>(flags & static_cast<uint8_t>(MASK::GCOLTAB));
        }
        
        uint8_t colorResolution(uint8_t flags) {
            uint8_t value = (flags & static_cast<uint8_t>(MASK::COLRES)) >> 4;
            return value + 1;
        }
    
        bool isGCTSorted(uint8_t flags) {
            return static_cast<bool>(flags & static_cast<uint8_t>(MASK::SORTED));
        }
    
        uint16_t GCTSize(uint8_t flags) {
            uint16_t value = flags & static_cast<uint8_t>(MASK::GCTSIZE);
            return static_cast<uint16_t>(2 << value);
        }
    } // namespace LSD

    namespace Image {
        bool hasLocalColorTable(uint8_t flags) {
            return static_cast<bool>(flags & static_cast<uint8_t>(MASK::LCOLTAB));
        }

        bool isInterlaced(uint8_t flags) {
            return static_cast<bool>(flags & static_cast<uint8_t>(MASK::INTERLACE));
        }

        bool isLCTSorted(uint8_t flags) {
            return static_cast<bool>(flags & static_cast<uint8_t>(MASK::INTERLACE));
        }

        uint16_t LCTSize(uint8_t flags) {
            uint16_t value = flags & static_cast<uint8_t>(MASK::LCTSIZE);
            return static_cast<uint16_t>(2 << value);
        }
    } // namespace Image
    
    namespace GCont {
        uint8_t disposalMethod(uint8_t flags) {
            return static_cast<bool>(flags & static_cast<uint8_t>(MASK::DISPOSAL));
        }

        bool needsUserInput(uint8_t flags) {
            return static_cast<bool>(flags & static_cast<uint8_t>(MASK::USERINPUT));
        }

        bool isTransparent(uint8_t flags) {
            return static_cast<bool>(flags & static_cast<uint8_t>(MASK::TRANSPARENT));
        }
    } // namespace GCont
    
    

} // namespace GIFLSDFlags

