// MapModule.cpp
// MapModule 类的实现：加载路网与地图，并直接切换道路开放状态。

#include "MapModule.h"
#include "Console.h"

#include <iostream>

// 加载路网和地图。两个都成功才算加载成功。
// roadsPath_ 记住道路文件的路径，之后切换道路开放状态时用它保存。
bool MapModule::load(const std::string& directory, std::string& error) {
    roadsPath_ = directory + "/roads.txt";
    return graph_.load(directory, error) && display_.load(directory + "/map.txt", error);
}

// 道路开放状态管理：直接显示地图并读取道路编号，
// 每次操作后保留地图，按回车刷新并继续。
void MapModule::manageRoads() {
    while (true) {
        Console::clear();
        display_.printRoadManagementMap(graph_);
        std::cout << "道路颜色：";
        Console::writeColored("绿色＝开放", Console::Green);
        std::cout << "    ";
        Console::writeColored("红色＝关闭", Console::Red);
        std::cout << "    ";
        Console::writeColored("黄色＝路口编号", Console::Yellow);
        std::cout << '\n';
        std::cout << "编号规则：路口号-方向（1上 2下 3左 4右）；"
                     "同一条路输入任意一端的编号都可以。\n";
        std::cout << "操作：输入道路编号，切换该道路的开放/关闭状态；直接回车或输入 0 返回。\n";
        // 不再设置次级菜单：输入编号即直接切换该道路的开放状态。
        const std::string roadId = Console::readLine("道路编号：");
        // 直接回车或输入流结束都返回管理端主菜单。
        if (!std::cin || roadId.empty() || roadId == "0") {
            return;
        }
        const Road* current = graph_.findRoad(roadId);
        if (!current) {
            std::cout << "不存在道路 " << roadId << "。\n";
        } else {
            // 找到道路后取反当前状态，并立即保存 roads.txt。
            const bool state = !current->isOpen();
            graph_.setRoadOpen(roadId, state);
            std::string error;
            if (graph_.saveRoads(roadsPath_, error)) {
                std::cout << current->id()
                          << (state ? " 已恢复开放。\n" : " 已关闭。\n");
            } else {
                std::cout << error << '\n';
            }
        }
        // 这里不清屏：输入道路编号和查看操作结果时，地图一直保留在上方。
        Console::waitForEnter("按回车键刷新道路地图……");
    }
}
