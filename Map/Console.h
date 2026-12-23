// Console.h
// 控制台工具：负责清屏、读取一行输入、按颜色输出，以及计算显示宽度。
// 所有函数都是静态函数，可直接用 Console::xxx 调用。

#pragma once

#include <string>
#include <vector>


// 控制台相关功能的工具类。
class Console {
public:
    // 输出文字时使用的颜色编号（用 ANSI 转义序列实现）。
    enum Color : unsigned char {
        Default = 0, Cyan = 1, Red = 2, Yellow = 3, Blue = 4,
        Purple = 5, Green = 6, Gray = 7
    };

    // 把控制台切换为 UTF-8 编码，防止中文乱码。
    static void initialize();
    // 清空整个控制台屏幕。
    static void clear();
    // 显示提示并读取一行输入，返回去掉首尾空白后的内容。
    static std::string readLine(const std::string& prompt);
    // 显示提示并等待用户按回车键。
    static void waitForEnter(const std::string& prompt);
    // 用指定颜色输出一段文字。
    static void writeColored(const std::string& value, unsigned char role);
    // 计算字符串在终端里占用的列数（中文等宽字符按 2 列算）。
    static int textWidth(const std::string& value);
    // 按终端显示宽度把文本拆成多行，maxWidth 是每行允许的最大列数。
    static std::vector<std::string> wrapText(const std::string& text,
                                             int maxWidth);
};

