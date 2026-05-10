#include "gif.hpp"
#include "gif_exception.hpp"

#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " GIF\n";
        return 1;
    }

    try {
        GIF gif{argv[1]};
        if (argc > 2) {
            while (true) {
                gif.play();
            }
        } else gif.print(false);
    } catch (GIFException* e) {
        std::cerr << argv[1] << ": " << e->what() << "\n";
        return 2;
    }

    return 0;
}