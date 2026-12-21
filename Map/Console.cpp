#include "Console.h"

#include <cstdlib>
#include <iostream>

namespace CuoGaoFeng {

void Console::initialize() {
    // 切换控制台编码，避免中文在 Windows 控制台中显示为乱码。
    std::system("chcp 65001 > nul");
}

void Console::clear() {
    std::cout << "\x1b[2J\x1b[3J\x1b[H" << std::flush;
}

std::string Console::readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string value;
    if (!std::getline(std::cin, value)) return {};
    const std::size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const std::size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

void Console::waitForEnter(const std::string& prompt) {
    std::cout << '\n' << prompt;
    std::string ignored;
    std::getline(std::cin, ignored);
}

void Console::writeColored(const std::string& value, unsigned char role) {
    if (role == Default) {
        std::cout << value;
        return;
    }
    const char* color = "\x1b[96m";
    switch (role) {
    case Red:
        color = "\x1b[91m";
        break;
    case Yellow:
        color = "\x1b[93m";
        break;
    case Blue:
        color = "\x1b[94m";
        break;
    case Purple:
        color = "\x1b[95m";
        break;
    case Green:
        color = "\x1b[92m";
        break;
    case Gray:
        color = "\x1b[90m";
        break;
    default:
        break;
    }
    std::cout << color << value << "\x1b[0m";
}

} // namespace CuoGaoFeng
