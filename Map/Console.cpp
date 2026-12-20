#include "Console.h"

#include <iostream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace CuoGaoFeng {
namespace {

bool g_colorEnabled = false;
#ifdef _WIN32
HANDLE g_outputHandle = INVALID_HANDLE_VALUE;
WORD g_originalAttributes = 0;
#endif
bool g_useAnsi = false;

} // namespace

void Console::initialize() {
    g_colorEnabled = false;
    g_useAnsi = false;
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    g_outputHandle = output;
    DWORD mode = 0;
    if (output != INVALID_HANDLE_VALUE &&
        GetConsoleMode(output, &mode) != 0) {
        CONSOLE_SCREEN_BUFFER_INFO info{};
        if (GetConsoleScreenBufferInfo(output, &info) != 0) {
            g_originalAttributes = info.wAttributes;
        }
        if (SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0) {
            g_useAnsi = true;
        }
        g_colorEnabled = true;
    }
#else
    g_useAnsi = isatty(STDOUT_FILENO) != 0;
    g_colorEnabled = g_useAnsi;
#endif
}

void Console::clear() {
    if (g_useAnsi) {
        // 先擦掉可见页，再清空滚动区。长地图超出窗口的部分也会随页面切换清除。
        std::cout << "\x1b[2J\x1b[3J\x1b[H" << std::flush;
#ifdef _WIN32
    } else if (g_colorEnabled && g_outputHandle != INVALID_HANDLE_VALUE) {
        std::cout.flush();
        CONSOLE_SCREEN_BUFFER_INFO info{};
        if (GetConsoleScreenBufferInfo(g_outputHandle, &info) != 0) {
            const DWORD cells = static_cast<DWORD>(info.dwSize.X) *
                                static_cast<DWORD>(info.dwSize.Y);
            const COORD home{0, 0};
            DWORD written = 0;
            FillConsoleOutputCharacterA(g_outputHandle, ' ', cells, home,
                                        &written);
            FillConsoleOutputAttribute(g_outputHandle, info.wAttributes, cells,
                                       home, &written);
            SetConsoleCursorPosition(g_outputHandle, home);
        }
#endif
    }
}

std::string Console::readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string value;
    if (!std::getline(std::cin, value)) return {};
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

void Console::waitForEnter(const std::string& prompt) {
    std::cout << '\n' << prompt;
    std::string ignored;
    std::getline(std::cin, ignored);
}

bool Console::colorEnabled() {
    return g_colorEnabled;
}

int Console::width() {
#ifdef _WIN32
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info{};
    if (output != INVALID_HANDLE_VALUE &&
        GetConsoleScreenBufferInfo(output, &info) != 0) {
        return static_cast<int>(info.srWindow.Right - info.srWindow.Left + 1);
    }
#endif
    return 120;
}

void Console::writeColored(const std::string& value, unsigned char role) {
    if (!g_colorEnabled || role == 0) {
        std::cout << value;
        return;
    }
    if (g_useAnsi) {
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
        return;
    }
#ifdef _WIN32
    WORD attributes = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE |
                      FOREGROUND_INTENSITY;
    switch (role) {
    case Cyan:
        attributes = FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        break;
    case Red:
        attributes = FOREGROUND_RED | FOREGROUND_INTENSITY;
        break;
    case Yellow:
        attributes = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        break;
    case Blue:
        attributes = FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        break;
    case Purple:
        attributes = FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        break;
    case Green:
        attributes = FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        break;
    case Gray:
        attributes = FOREGROUND_INTENSITY;
        break;
    default:
        break;
    }
    std::cout.flush();
    SetConsoleTextAttribute(g_outputHandle, attributes);
    std::cout << value << std::flush;
    SetConsoleTextAttribute(g_outputHandle, g_originalAttributes);
#else
    std::cout << value;
#endif
}

} // namespace CuoGaoFeng
