#include "Map/Console.h"
#include "Map/MapModule.h"
#include "Traffic/TrafficModule.h"
#include "Navigation/SystemUI.h"

#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    using namespace CuoGaoFeng;
    Console::initialize();

    // 默认使用程序所在目录下的 data 文件夹。
    std::string directory = argc > 1 ? argv[1] : "data";
    if (argc == 1) {
        const std::string program = argv[0];
        const std::size_t slash = program.find_last_of("\\/");
        if (slash != std::string::npos) {
            directory = program.substr(0, slash + 1) + "data";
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
