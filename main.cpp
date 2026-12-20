#include "Map/Console.h"
#include "Map/MapModule.h"
#include "Traffic/TrafficModule.h"
#include "Navigation/SystemUI.h"

#include <filesystem>
#include <iostream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

int main(int argc, char* argv[]) {
    using namespace CuoGaoFeng;
    Console::initialize();

    // 默认从可执行文件旁的 data 读取。显式传入的数据目录相对于调用者解析。
    const std::string directory = argc > 1 ? argv[1] : "data";
    if (argc == 1) {
#ifdef _WIN32
        wchar_t path[32768]{};
        const auto length = GetModuleFileNameW(nullptr, path, 32768);
        if (!length || length == 32768) {
            std::cerr << "无法定位程序目录。\n";
            return 1;
        }
        const std::filesystem::path executable(path);
#else
        const std::filesystem::path executable(argv[0]);
#endif
        if (executable.has_parent_path()) {
            std::error_code ec;
            std::filesystem::current_path(executable.parent_path(), ec);
            if (ec) {
                std::cerr << "无法进入程序目录。\n";
                return 1;
            }
        }
    }

    MapModule campus;
    TrafficModule traffic;
    SystemUI app(campus, traffic);
    std::string error;
    if (!campus.load(directory, error) || !traffic.load(directory, error) ||
        !app.load(directory, error)) {
        std::cerr << "系统初始化失败：" << error << '\n';
        return 1;
    }
    app.run();
    return 0;
}
