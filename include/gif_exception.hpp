#ifndef GIF_EXCEPTION_HPP
#define GIF_EXCEPTION_HPP

#include <exception>
#include <string>

class GIFException : public std::exception {
public:
    GIFException(const char* msg) : message(msg) {}

    const char* what() const noexcept override {
        return message.c_str();
    }
private:
    std::string message;
};

#endif // GIF_EXCEPTION_HPP