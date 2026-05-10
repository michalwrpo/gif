#include "gif.hpp"

#include "gif_exception.hpp"
#include "gif_flags.hpp"
#include "lzw.hpp"

#include <chrono>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <thread>

#ifdef _WIN32
    #include <io.h>
    #define isatty _isatty
    #define fileno _fileno
#else
    #include <unistd.h>
#endif

void GIF::handleExtension(std::istream& gifstrm, Frame& f) {
    uint8_t extType{};
    gifstrm.read(reinterpret_cast<char*>(&extType), sizeof(uint8_t));
    uint8_t blockSize{};
    gifstrm.read(reinterpret_cast<char*>(&blockSize), sizeof(uint8_t));

    switch (extType) {
    case 0x01: // Plain Text
        this->ignoredExtensions.push_back("Plain Text Extension");       
        break;
    case 0xF9: // Graphic Control
        {
            uint8_t flags{};
            gifstrm.read(reinterpret_cast<char*>(&flags), sizeof(uint8_t));
            f.disposal = GIFMasks::GCont::disposalMethod(flags);
            f.userInput = GIFMasks::GCont::needsUserInput(flags);
            f.transparent = GIFMasks::GCont::isTransparent(flags);
            gifstrm.read(reinterpret_cast<char*>(&f.delay), sizeof(uint16_t));
            gifstrm.read(reinterpret_cast<char*>(&f.transparentColor), sizeof(uint8_t));
            gifstrm.ignore(1);
        }
        return;
    case 0xFE: // Comment
        {
            char data[256];
            std::string comment{};

            while (blockSize > 0) {
                gifstrm.read(data, blockSize);
                comment += data;
                gifstrm.read(reinterpret_cast<char*>(&blockSize), sizeof(uint8_t));
            }
            comments.push_back(comment);
        }
        return;
    case 0xFF: // Application Extension
        {
            char appName[12];
            gifstrm.read(appName, 11);
            appName[11] = '\0';

            std::string app { appName };
            if (app == "NETSCAPE2.0") {
                gifstrm.ignore(2);
                gifstrm.read(reinterpret_cast<char*>(&repetitions), sizeof(uint16_t));
                gifstrm.ignore(1);
                return;
            } 
            this->ignoredExtensions.push_back("Application Extension " + app);
            gifstrm.read(reinterpret_cast<char*>(&blockSize), sizeof(uint8_t));
        }
        break;
    default:
        this->ignoredExtensions.push_back("Unknown: " + std::to_string(extType));
        break;
    }
    
    while (blockSize > 0) {
        gifstrm.ignore(blockSize);
        gifstrm.read(reinterpret_cast<char*>(&blockSize), sizeof(uint8_t));
    }
}

void GIF::readImage(std::istream& gifstrm, Frame& f) {
    gifstrm.read(reinterpret_cast<char*>(&f.leftPos), sizeof(uint16_t));
    gifstrm.read(reinterpret_cast<char*>(&f.topPos), sizeof(uint16_t));
    gifstrm.read(reinterpret_cast<char*>(&f.imgWidth), sizeof(uint16_t));
    gifstrm.read(reinterpret_cast<char*>(&f.imgHeight), sizeof(uint16_t));
    {
        uint8_t flags{};
        gifstrm.read(reinterpret_cast<char*>(&flags), sizeof(uint8_t));

        f.interlace = GIFMasks::Image::isInterlaced(flags);
        f.LCTSorted = GIFMasks::Image::isLCTSorted(flags);
        f.LCTSize = GIFMasks::Image::hasLocalColorTable(flags) ? GIFMasks::Image::LCTSize(flags) : 0;
    }

    for (uint16_t i = 0; i < f.LCTSize; ++i) {
        uint8_t r{};
        uint8_t g{};
        uint8_t b{};

        gifstrm.read(reinterpret_cast<char*>(&r), sizeof(uint8_t));
        gifstrm.read(reinterpret_cast<char*>(&g), sizeof(uint8_t));
        gifstrm.read(reinterpret_cast<char*>(&b), sizeof(uint8_t));

        f.localColorTable.push_back({r, g, b});
    }

    uint8_t startingBits{};
    gifstrm.read(reinterpret_cast<char*>(&startingBits), sizeof(uint8_t));

    uint8_t blockSize{};
    gifstrm.read(reinterpret_cast<char*>(&blockSize), sizeof(uint8_t));

    std::vector<char> imgData{};

    while (blockSize > 0) {
        for (uint8_t i { 0 }; i < blockSize; ++i) {
            char byte{};
            gifstrm.read(&byte, sizeof(char));
            imgData.push_back(byte);
        }
        gifstrm.read(reinterpret_cast<char*>(&blockSize), sizeof(uint8_t));
    }
    
    f.colorIndices = decode_lzw(imgData, startingBits);

    this->frames.push_back(f);
    f = {};
}


GIF::GIF(std::string filename) {
    std::ifstream gifstrm{ filename, std::ios::binary };
    if (!gifstrm)
        throw new std::runtime_error("File does not exist.");

    char s[GIF::BUFSIZE] {};
    

    gifstrm.read(s, 6);
    this->version = static_cast<std::string>(s);

    gifstrm.read(reinterpret_cast<char*>(&logicalScreenWidth), sizeof(uint16_t));
    gifstrm.read(reinterpret_cast<char*>(&logicalScreenHeight), sizeof(uint16_t));

    {
        uint8_t flags{};
        gifstrm.read(reinterpret_cast<char*>(&flags), sizeof(uint8_t));
        this->setLSDFlags(flags);
    }

    gifstrm.read(reinterpret_cast<char*>(&BGColorIndex), sizeof(uint8_t));
    gifstrm.read(reinterpret_cast<char*>(&pixelAspectRatio), sizeof(uint8_t));


    for (uint16_t i = 0; i < GCTSize; ++i) {
        uint8_t r{};
        uint8_t g{};
        uint8_t b{};

        gifstrm.read(reinterpret_cast<char*>(&r), sizeof(uint8_t));
        gifstrm.read(reinterpret_cast<char*>(&g), sizeof(uint8_t));
        gifstrm.read(reinterpret_cast<char*>(&b), sizeof(uint8_t));

        this->globalColorTable.push_back({r, g, b});
    } 

    Frame f{};
    while (!gifstrm.eof()) {
        uint8_t blockType{};
        gifstrm.read(reinterpret_cast<char*>(&blockType), sizeof(uint8_t));

        switch (blockType) {
        case 0x21:
            handleExtension(gifstrm, f);
            break;
        case 0x2C: // Image Descriptor
            readImage(gifstrm, f);
            break;
        case 0x3B:
            return;
        
        default:
            std::cout << "Unknown block\n";
            break;
        }
    }
    
    throw new GIFException("No trailer found.");
}

void GIF::print(bool printImages) const {
    std::cout << std::boolalpha; 

    std::cout << "Version: " << version << "\n";
    std::cout << "Logical Screen Size: " << logicalScreenWidth << " x " << logicalScreenHeight << "\n";
    std::cout << "Repetitions: " << (repetitions > 0 ? std::to_string(repetitions) : "Infinite") << "\n"; 
    std::cout << "Global Color Table: " << (GCTSize > 0) << "\n";
    std::cout << "Color Resolution: " << static_cast<int>(colorResolution) << "\n";
    std::cout << "Sort Flag: " << GCTSorted << "\n";
    std::cout << "Size of Global Color Table: " << GCTSize << "\n";
    std::cout << "Background Color Index: " << static_cast<int>(BGColorIndex) << "\n";

    {
        std::cout << "Pixel Aspect Ratio: ";

        if (pixelAspectRatio > 0) {
            int w { pixelAspectRatio + 15 };
            int h { 64 };
            while (w % 2 == 0 && h % 2 == 0) {
                w /= 2;
                h /= 2;
            }
    
            std::cout << w << ":" << h << "\n";
        } else {
            std::cout << "Unknown\n";
        }
    }

    if (GCTSize > 0) {
        std::cout << "\nGlobal Color Table:\n";
        for (uint16_t i = 0; i < GCTSize; ++i)
            std::cout << "\t" << std::setw(3) << i << ": " << globalColorTable[i] << "\n";
    }

    std::cout << "\nFrames:\n";
    
    for (Frame f : frames) {
        std::cout << "\nImage Top-Left Corner: (" << f.leftPos << ", " << f.topPos << ")\n";   
        std::cout << "Image Size: " << f.imgWidth << " x " << f.imgHeight << "\n";
        std::cout << "Local Color Table: " << (f.LCTSize > 0) << "\n";
        std::cout << "Interlaced: " << f.interlace << "\n";
        std::cout << "Sort Flag: " << f.LCTSorted << "\n";
        std::cout << "Disposal Method: " << static_cast<int>(f.disposal) << "\n";
        std::cout << "Delay Time: " << f.delay << "\n";
        std::cout << "Transparent Index: " << (f.transparent 
                    ? std::to_string(static_cast<int>(f.transparentColor)) 
                    : std::string{"None"}) << "\n";
        std::cout << "Size of Local Color Table: " << f.LCTSize << "\n"; 

        // if (f.LCTSize > 0) {
        //     std::cout << "\nLocal Color Table:\n";
        //     for (uint16_t i = 0; i < f.LCTSize; ++i)
        //         std::cout << "\t" << std::setw(3) << i << ": " << f.localColorTable[i] << "\n";
        // }



        if (printImages) {
            std::cout << "Image:\n\t";
    
            bool tty = isatty(fileno(stdout));
            if (!tty) std::cout << std::hex;
    
            for (size_t i = 0; i < f.colorIndices.size(); ++i) {
                if (i > 0 && i % f.imgWidth == 0) std::cout << "\n\t";
    
                if (f.transparent && f.colorIndices[i] == f.transparentColor)  {
                    std::cout << "  ";
                    continue;
                }

                if (tty) {
                    Color c{};
                    if (f.LCTSize > 0) c = f.localColorTable[f.colorIndices[i]];
                    else c = globalColorTable[f.colorIndices[i]];
        
                    std::string color = std::to_string(c.r) + ";"
                                    + std::to_string(c.g) + ";"
                                    + std::to_string(c.b);
        
                    
                    std::cout << "\x1B[48;2;" << color << "m\x1B[38;2;" << color << "m  \x1B[49m\x1B[39m";
                } else {
                    std::cout << std::setw(3) << static_cast<int>(f.colorIndices[i]);
                }
            }
            std::cout << std::dec;
    
            std::cout << "\n";
        }
    }
    
    if (comments.size() > 0) std::cout << "\nComments:\n";

    for (std::string comment : comments) {
        std::cout << " - " << comment << "\n";
    }

    if (ignoredExtensions.size() > 0) {
        std::cout << "\nIgnored extensions: ";
        for (std::string ext : ignoredExtensions) {
            std::cout << ext << ", ";
        }
        std::cout << "\b\b  \n";
    }

}

void GIF::play() const {
    for (size_t j = 0; j < frames.size(); ++j) {
        std::cout << "\x1B[1;1H";
        Frame f = frames[j];
        std::vector<uint8_t> pixels{ f.colorIndices };

        if (pixels.empty()) {
            for (size_t i = j; i > 0; --i) {

                if (!frames[i - 1].colorIndices.empty()) {
                    pixels = frames[i - 1].colorIndices;
                    break;
                }
            }
        }

        for (size_t i = 0; i < pixels.size(); ++i) {
            if (i > 0 && i % f.imgWidth == 0) std::cout << "\n\t";

            if (f.transparent && pixels[i] == f.transparentColor)  {
                std::cout << "  ";
                continue;
            }

            Color c{};
            if (f.LCTSize > 0) c = f.localColorTable[pixels[i]];
            else c = globalColorTable[pixels[i]];

            std::string color = std::to_string(c.r) + ";"
                            + std::to_string(c.g) + ";"
                            + std::to_string(c.b);

            
            std::cout << "\x1B[48;2;" << color << "m\x1B[38;2;" << color << "m  \x1B[49m\x1B[39m";
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(f.delay * 10));
    }
}


void GIF::setLSWidth(uint16_t width) {
    this->logicalScreenWidth = width;
}

void GIF::setLSHeight(uint16_t height) {
    this->logicalScreenHeight = height;
}


void GIF::setLSDFlags(uint8_t flagsByte) {
    this->colorResolution = GIFMasks::LSD::colorResolution(flagsByte);
    this->GCTSorted = GIFMasks::LSD::isGCTSorted(flagsByte);
    this->GCTSize = GIFMasks::LSD::hasGlobalColorTab(flagsByte) ? GIFMasks::LSD::GCTSize(flagsByte) : 0;
}

void GIF::setBGColorIndex(uint8_t colorIndex) {
    this->BGColorIndex = colorIndex;
}

void GIF::setPixelAspectRatio(uint8_t aspectRatio) {
    this->pixelAspectRatio = aspectRatio;
}

bool GIF::hasGlobalColorTable() const { return GCTSize > 0; }
bool GIF::isGCTSorted() const { return GCTSorted; }

const std::string& GIF::getVersion() const { return version; }
uint16_t GIF::getLogicalScreenWidth() const { return logicalScreenWidth; }
uint16_t GIF::getLogicalScreenHeight() const { return logicalScreenHeight; }
uint16_t GIF::getColorResolution() const { return colorResolution; }
uint16_t GIF::getGCTSize() const { return GCTSize; }
uint16_t GIF::getBGColorIndex() const { return BGColorIndex; }
uint16_t GIF::getPixelAspectRatio() const { return pixelAspectRatio; }
const std::vector<Color>& GIF::getGlobalColorTable() const { return globalColorTable; }
