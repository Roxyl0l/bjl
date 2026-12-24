// MapModule.cpp
// MapModule 类的实现：加载路网与地图，并实现道路管理菜单。

#include "MapModule.h"
#include "Console.h"

#include <iostream>

// 加载路网和地图。两个都成功才算加载成功。
// roadsPath_ 记住道路 TXT 文件的路径，之后增删改道路时用它保存。
bool MapModule::load(const std::string& directory, std::string& error) {
    roadsPath_ = directory + "/roads.txt";
    return graph_.load(directory, error) && display_.load(directory + "/map.txt", error);
}

// 道路管理主菜单：显示管理端道路地图和操作选项，
// 选 0（或输入结束）时返回，其他选择交给 changeRoad 处理。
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
        std::cout << "[1] 切换开放状态  [2] 修改道路  [3] 新增道路  [4] 删除道路  [0] 返回\n";
        const std::string choice = Console::readLine("请选择：");
        // !std::cin 表示输入流已经结束，此时也要退出菜单，避免死循环。
        if (!std::cin || choice == "0") {
            return;
        }
        // 这里不清屏：输入道路编号和查看操作结果时，地图一直保留在上方。
        changeRoad(choice);
        Console::waitForEnter("按回车键刷新道路地图……");
    }
}

// 处理道路管理的具体操作：
// 1 切换道路开放状态，2 修改道路，3 新增道路，4 删除道路。
// 修改成功后都会调用 saveRoads 把最新道路写回 CSV。
void MapModule::changeRoad(const std::string& choice) {
    std::string error;
    if (choice == "1") {
        // 切换开放状态：先找到这条道路，再取反当前状态。
        const std::string roadId = Console::readLine("道路编号：");
        const Road* current = graph_.findRoad(roadId);
        if (!current) {
            std::cout << "不存在道路 " << roadId << "。\n";
            return;
        }
        const bool state = !current->isOpen();
        graph_.setRoadOpen(roadId, state);
        if (graph_.saveRoads(roadsPath_, error)) {
            std::cout << current->id()
                      << (state ? " 已恢复开放。\n" : " 已关闭。\n");
        } else {
            std::cout << error << '\n';
        }
    } else if (choice == "2") {
        // 修改道路：读取新长度和名称，检查输入后再调用 modifyRoad。
        const std::string roadId = Console::readLine("道路编号：");
        if (!graph_.findRoad(roadId)) {
            std::cout << "不存在道路 " << roadId << "。\n";
            return;
        }
        const std::string metersText = Console::readLine("新的长度（米）：");
        const std::string name = Console::readLine("新的道路名称：");
        try {
            const int meters = std::stoi(metersText);
            // CSV 用英文逗号分隔字段，所以名称里不能出现逗号。
            if (name.find(',') != std::string::npos) {
                error = "道路名称不能包含英文逗号";
            } else {
                graph_.modifyRoad(roadId, meters, name, error);
            }
        } catch (...) {
            error = "道路长度必须是整数";
        }
        // 先检查修改自身的错误，成功后再保存；任一环节失败都显示错误信息。
        if (!error.empty() || !graph_.saveRoads(roadsPath_, error)) {
            std::cout << error << '\n';
        } else {
            std::cout << "道路已修改。\n";
        }
    } else if (choice == "3") {
        // 新增道路：编号由两端节点自动生成，不再手工输入。
        const std::string from = Console::readLine("起点节点：");
        const std::string to = Console::readLine("终点节点：");
        const std::string metersText = Console::readLine("长度（米）：");
        const std::string name = Console::readLine("道路名称：");
        std::string generatedId;
        try {
            const int meters = std::stoi(metersText);
            // 名称为空或含逗号都不允许写入 CSV。
            if (name.empty() || name.find(',') != std::string::npos) {
                error = "道路名称不能为空，也不能包含英文逗号";
            } else {
                generatedId = graph_.generateRoadId(from, to, error);
                if (!generatedId.empty()) {
                    graph_.addRoad(
                        Road(generatedId, from, to, meters, true, name), error);
                }
            }
        } catch (...) {
            error = "道路长度必须是整数";
        }
        // 新增成功后保存；失败时输出具体原因。
        if (!error.empty() || !graph_.saveRoads(roadsPath_, error)) {
            std::cout << error << '\n';
        } else {
            std::cout << "道路已新增，编号：" << generatedId << "。\n";
        }
    } else if (choice == "4") {
        // 删除道路：先删除道路，成功后再保存 CSV。
        const std::string roadId = Console::readLine("要删除的道路编号：");
        const std::string canonical = graph_.resolveRoadId(roadId);
        if (graph_.removeRoad(roadId, error) &&
            graph_.saveRoads(roadsPath_, error)) {
            std::cout << "道路 " << canonical << " 已删除。\n";
        } else {
            std::cout << (error.empty() ? "道路删除失败。" : error) << '\n';
        }
    } else {
        // 输入了菜单以外的内容。
        std::cout << "请输入 0、1、2、3 或 4。\n";
    }
}
