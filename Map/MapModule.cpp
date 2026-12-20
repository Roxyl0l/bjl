#include "MapModule.h"
#include "Console.h"

#include <iostream>

namespace CuoGaoFeng {

bool MapModule::load(const std::string& directory, std::string& error) {
    roadsPath_ = directory + "/roads.csv";
    return graph_.load(directory, error) && display_.load(directory + "/map.txt", error);
}

void MapModule::manageRoads() {
    while (true) {
        std::cout << "\n道路列表（* 表示已关闭）：\n";
        for (const Road* road : graph_.allRoads()) {
            std::cout << road->id() << "  " << road->name() << "  "
                      << road->from() << " <-> " << road->to() << "  "
                      << road->meters() << "米"
                      << (road->isOpen() ? "" : "  *已关闭") << '\n';
        }
        std::cout << "[1] 切换开放状态  [2] 修改道路  [3] 新增道路  [4] 删除道路  [0] 返回\n";
        const std::string choice = Console::readLine("请选择：");
        if (!std::cin || choice == "0") {
            return;
        }
        Console::clear();
        changeRoad(choice);
        Console::waitForEnter("按回车键返回道路列表……");
        Console::clear();
    }
}

void MapModule::changeRoad(const std::string& choice) {
    std::string error;
    if (choice == "1") {
        const std::string roadId = Console::readLine("道路编号：");
        const Road* current = graph_.findRoad(roadId);
        if (!current) {
            std::cout << "不存在道路 " << roadId << "。\n";
            return;
        }
        const bool newState = !current->isOpen();
        graph_.setRoadOpen(roadId, newState);
        if (graph_.saveRoads(roadsPath_, error)) {
            std::cout << roadId << (newState ? " 已恢复开放。\n" : " 已关闭。\n");
        } else {
            std::cout << error << '\n';
        }
    } else if (choice == "2") {
        const std::string roadId = Console::readLine("道路编号：");
        if (!graph_.findRoad(roadId)) {
            std::cout << "不存在道路 " << roadId << "。\n";
            return;
        }
        const std::string metersText = Console::readLine("新的长度（米）：");
        const std::string name = Console::readLine("新的道路名称：");
        try {
            const int meters = std::stoi(metersText);
            if (name.find(',') != std::string::npos) {
                error = "道路名称不能包含英文逗号";
            } else {
                graph_.modifyRoad(roadId, meters, name, error);
            }
        } catch (...) {
            error = "道路长度必须是整数";
        }
        if (!error.empty() || !graph_.saveRoads(roadsPath_, error)) {
            std::cout << error << '\n';
        } else {
            std::cout << "道路已修改。\n";
        }
    } else if (choice == "3") {
        const std::string id = Console::readLine("新道路编号：");
        const std::string from = Console::readLine("起点节点：");
        const std::string to = Console::readLine("终点节点：");
        const std::string metersText = Console::readLine("长度（米）：");
        const std::string name = Console::readLine("道路名称：");
        try {
            const int meters = std::stoi(metersText);
            if (name.empty() || name.find(',') != std::string::npos) {
                error = "道路名称不能为空，也不能包含英文逗号";
            } else {
                graph_.addRoad(Road(id, from, to, meters, true, name), error);
            }
        } catch (...) {
            error = "道路长度必须是整数";
        }
        if (!error.empty() || !graph_.saveRoads(roadsPath_, error)) {
            std::cout << error << '\n';
        } else {
            std::cout << "道路已新增。\n";
        }
    } else if (choice == "4") {
        const std::string roadId = Console::readLine("要删除的道路编号：");
        if (graph_.removeRoad(roadId, error) &&
            graph_.saveRoads(roadsPath_, error)) {
            std::cout << "道路已删除。\n";
        } else {
            std::cout << (error.empty() ? "道路删除失败。" : error) << '\n';
        }
    } else {
        std::cout << "请输入 0、1、2、3 或 4。\n";
    }
}

} // namespace CuoGaoFeng
