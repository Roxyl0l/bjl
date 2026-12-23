// Console.cpp
// Console 类的实现：
// - isWideCodePoint 判断一个 Unicode 码点是否占两列；
// - textWidth 解析 UTF-8 字节并累加显示宽度；
// - 其他函数负责清屏、读输入和彩色输出。

#include "Console.h"

#include <cstdlib>
#include <iostream>


// 判断一个 Unicode 码点是否属于“宽字符”（在终端中占 2 列）。
// 这里列出常见的中文、日文、韩文、全角符号等区间，
// 例如 0x4E00~0x9FFF 是常用汉字区。
static bool isWideCodePoint(unsigned int codePoint) {
    return (codePoint >= 0x1100 && codePoint <= 0x115F) ||
           (codePoint >= 0x2E80 && codePoint <= 0x303E) ||
           (codePoint >= 0x3041 && codePoint <= 0x33FF) ||
           (codePoint >= 0x3400 && codePoint <= 0x4DBF) ||
           (codePoint >= 0x4E00 && codePoint <= 0x9FFF) ||
           (codePoint >= 0xA000 && codePoint <= 0xA4CF) ||
           (codePoint >= 0xAC00 && codePoint <= 0xD7A3) ||
           (codePoint >= 0xF900 && codePoint <= 0xFAFF) ||
           (codePoint >= 0xFE10 && codePoint <= 0xFE19) ||
           (codePoint >= 0xFE30 && codePoint <= 0xFE6F) ||
           (codePoint >= 0xFF00 && codePoint <= 0xFF60) ||
           (codePoint >= 0xFFE0 && codePoint <= 0xFFE6);
}


void Console::initialize() {
    // 切换控制台编码，避免中文在 Windows 控制台中显示为乱码。
    std::system("chcp 65001 > nul");
}

void Console::clear() {
    // 依次发送“清屏”“清滚动缓冲区”“光标回到左上角”三个转义序列。
    std::cout << "\x1b[2J\x1b[3J\x1b[H" << std::flush;
}

// 读取一行输入：
// 1. 先输出 prompt 提示；
// 2. 用 getline 读取整行，失败（如输入结束）时返回空字符串；
// 3. 去掉首尾的空格、制表符和换行符。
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
    // 先换行并显示提示，然后读取一行（内容会被忽略）来等待回车。
    std::cout << '\n' << prompt;
    std::string ignored;
    std::getline(std::cin, ignored);
}

void Console::writeColored(const std::string& value, unsigned char role) {
    if (role == Default) {
        std::cout << value;
        return;
    }
    // 各颜色对应的 ANSI 转义序列，默认用亮青色。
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
    // \x1b[0m 用于恢复终端默认颜色，避免影响后面的输出。
    std::cout << color << value << "\x1b[0m";
}

// 计算字符串在终端中的显示宽度。
// UTF-8 中：ASCII 字符占 1 字节、1 列；中文等多字节字符按 Unicode 规则
// 解码后，宽字符算 2 列，其他字符算 1 列。
int Console::textWidth(const std::string& text) {
    int width = 0;
    for (std::size_t i = 0; i < text.size();) {
        const unsigned char first = static_cast<unsigned char>(text[i]);
        // ASCII 字符：直接算 1 列，并前进 1 个字节。
        if (first < 0x80) {
            ++width;
            ++i;
            continue;
        }
        // 根据首字节的高位判断后续还有几个字节，
        // 同时取出首字节中保存的码点起始位。
        int extra = 1;
        unsigned int codePoint = first;
        if ((first & 0xE0) == 0xC0) {
            extra = 1;
            codePoint = first & 0x1F;
        } else if ((first & 0xF0) == 0xE0) {
            extra = 2;
            codePoint = first & 0x0F;
        } else if ((first & 0xF8) == 0xF0) {
            extra = 3;
            codePoint = first & 0x07;
        } else {
            // 非法的 UTF-8 首字节：跳过它，避免死循环。
            ++i;
            continue;
        }
        // 剩余字节不够时说明字符串被截断，直接停止计算。
        if (i + static_cast<std::size_t>(extra) + 1 > text.size()) {
            break;
        }
        // 逐字节拼出完整的 Unicode 码点：每个后续字节低 6 位有效。
        for (int k = 1; k <= extra; ++k) {
            codePoint = (codePoint << 6) |
                        (static_cast<unsigned char>(
                             text[i + static_cast<std::size_t>(k)]) &
                         0x3F);
        }
        // 宽字符加 2 列，其他字符加 1 列，然后跳过这整个字符。
        width += isWideCodePoint(codePoint) ? 2 : 1;
        i += static_cast<std::size_t>(extra) + 1;
    }
    return width;
}

std::vector<std::string> Console::wrapText(const std::string& text,
                                           int maxWidth) {
    std::vector<std::string> lines;
    if (maxWidth <= 0) {
        lines.push_back(text);
        return lines;
    }
    std::string current;
    int currentWidth = 0;
    for (std::size_t i = 0; i < text.size();) {
        const unsigned char first = static_cast<unsigned char>(text[i]);
        int byteCount = 1;
        unsigned int codePoint = first;
        if (first < 0x80) {
            byteCount = 1;
        } else if ((first & 0xE0) == 0xC0) {
            byteCount = 2;
            codePoint = first & 0x1F;
        } else if ((first & 0xF0) == 0xE0) {
            byteCount = 3;
            codePoint = first & 0x0F;
        } else if ((first & 0xF8) == 0xF0) {
            byteCount = 4;
            codePoint = first & 0x07;
        } else {
            // 非法 UTF-8 首字节按 1 列处理，避免陷入死循环。
            if (!current.empty() && currentWidth + 1 > maxWidth) {
                lines.push_back(current);
                current.clear();
                currentWidth = 0;
            }
            current.push_back(text[i]);
            ++currentWidth;
            ++i;
            continue;
        }
        if (i + static_cast<std::size_t>(byteCount) > text.size()) {
            break;
        }
        for (int k = 1; k < byteCount; ++k) {
            codePoint = (codePoint << 6) |
                        (static_cast<unsigned char>(
                             text[i + static_cast<std::size_t>(k)]) &
                         0x3F);
        }
        const int charWidth = isWideCodePoint(codePoint) ? 2 : 1;
        if (currentWidth + charWidth > maxWidth && !current.empty()) {
            lines.push_back(current);
            current.clear();
            currentWidth = 0;
        }
        current.append(text, i, static_cast<std::size_t>(byteCount));
        currentWidth += charWidth;
        i += static_cast<std::size_t>(byteCount);
    }
    if (!current.empty() || lines.empty()) {
        lines.push_back(current);
    }
    return lines;
}
