#pragma once

#include <string>

namespace CuoGaoFeng {

class Console {
public:
    enum Color : unsigned char {
        Default = 0, Cyan = 1, Red = 2, Yellow = 3, Blue = 4,
        Purple = 5, Green = 6, Gray = 7
    };
    static void initialize();
    static void clear();
    static std::string readLine(const std::string& prompt);
    static void waitForEnter(const std::string& prompt);
    static bool colorEnabled();
    static int width();
    static void writeColored(const std::string& value, unsigned char role);
};

} // namespace CuoGaoFeng
