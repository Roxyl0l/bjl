#include "Map/Console.h"
#include "Map/MapModule.h"
#include "Traffic/TrafficModule.h"
#include "Navigation/SystemUI.h"

#include <iostream>
#include <string>

// 程序入口：创建地图、人流和界面对象，加载数据后启动主循环。
int main(int argc, char* argv[]) {
    using namespace CuoGaoFeng;
    // 切换控制台编码并开启彩色输出。
    Console::initialize();

    // 默认使用程序所在目录下的 data 文件夹。
    std::string directory = argc > 1 ? argv[1] : "data";
    if (argc == 1) {
        // argv[0] 通常是程序路径，截取最后一个斜杠之前的目录。
        const std::string program = argv[0];
        const std::size_t slash = program.find_last_of("\\/");
        if (slash != std::string::npos) {
            directory = program.substr(0, slash + 1) + "data";
        }
    }

    // 三个模块分别负责地图、人流统计和界面/导航。
    MapModule campus;
    TrafficModule traffic;
    SystemUI app(campus, traffic);

    // 任何一个模块加载失败都要停止程序，并输出错误原因。
    std::string error;
    if (!campus.load(directory, error) || !traffic.load(directory, error) ||
        !app.load(directory, error)) {
        std::cerr << "系统初始化失败：" << error << '\n';
        return 1;
    }

    // 进入账号入口和菜单循环。
    app.run();
    return 0;
}
