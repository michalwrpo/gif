#ifndef GIF_HPP
#define GIF_HPP

#include "color.hpp"

#include <cstdint>
#include <string>
#include <vector>


class GIF {
public:
    static constexpr int BUFSIZE { 256 };

    struct Frame {
        bool userInput{ false };
        bool transparent{ false };
        bool LCTSorted{ false };
        bool interlace{ false };
        uint8_t disposal{ 0 };
        uint8_t transparentColor{};
        uint16_t delay{};
        uint16_t leftPos{};
        uint16_t topPos{};
        uint16_t imgWidth{};
        uint16_t imgHeight{};
        uint16_t LCTSize{};

        std::vector<Color> localColorTable{};
        std::vector<uint8_t> colorIndices{};
    };

    GIF() = default;
    // GIF(std::string version) : version(version) {}
    GIF(std::string filename);

    void print(bool printImages) const;
    void play() const;

    void setLSDFlags(uint8_t flagsByte); // colorResolution, isGCTSorted, GCTSize

    void setLSWidth(uint16_t width);
    void setLSHeight(uint16_t height);
    void setBGColorIndex(uint8_t colorIndex);
    void setPixelAspectRatio(uint8_t aspectRatio);


    bool hasGlobalColorTable() const;
    bool isGCTSorted() const;

    const std::string& getVersion() const;
    uint16_t getLogicalScreenWidth() const;
    uint16_t getLogicalScreenHeight() const;
    uint16_t getColorResolution() const;
    uint16_t getGCTSize() const;
    uint16_t getBGColorIndex() const;
    uint16_t getPixelAspectRatio() const;
    const std::vector<Color>& getGlobalColorTable() const;

private:
    void readImage(std::istream& gifstrm, Frame& f);
    void handleExtension(std::istream& gifstrm, Frame& f);

    bool GCTSorted{ false };

    uint8_t colorResolution{};
    uint8_t BGColorIndex{};
    uint8_t pixelAspectRatio{};
    uint16_t logicalScreenWidth{};
    uint16_t logicalScreenHeight{};
    uint16_t GCTSize{};
    uint16_t repetitions{};

    std::string version{ "GIF87a" };

    std::vector<Color> globalColorTable{};
    std::vector<Frame> frames{};
    std::vector<std::string> comments{};
    std::vector<std::string> ignoredExtensions{};
}; // GIF

#endif // GIF_HPP