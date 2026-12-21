#include "TrafficModule.h"
#include "../Map/Console.h"
#include "../Map/MapModule.h"

#include <iostream>
#include <utility>

namespace CuoGaoFeng {

bool TrafficModule::load(const std::string& directory, std::string& error) {
    return traffic_.loadSchedule(directory + "/schedule.csv", error) &&
           announcements_.load(directory + "/announcements.csv", error);
}

void TrafficModule::showTrafficForTime(const MapModule& campus) const {
    const std::string time = Console::readLine("请输入时间（HH:MM）：");
    TrafficSnapshot snapshot;
    std::string error;
    if (!traffic_.buildSnapshot(campus.graph(), time, snapshot, error)) {
        std::cout << error << '\n';
        return;
    }
    Console::clear();
    std::cout << snapshot.inputTime << "  " << snapshot.slotName << "  道路拥挤情况\n";
    campus.display().printCongestionMap(campus.graph(), traffic_.levelCodes(snapshot));
}

void TrafficModule::showAnnouncements() const {
    announcements_.printAll();
}

void TrafficModule::manageAnnouncements() {
    announcements_.printAll();
    std::cout << "[1] 发布公告  [2] 修改公告  [3] 删除公告  [0] 返回\n";
    const std::string choice = Console::readLine("请选择：");
    if (!std::cin || choice == "0") {
        return;
    }
    Console::clear();
    changeAnnouncement(choice);
    Console::waitForEnter("按回车键返回管理端菜单……");
}

void TrafficModule::changeAnnouncement(const std::string& choice) {
    auto pending = announcements_;
    std::string success;
    if (choice == "1" || choice == "2") {
        const bool edit = choice == "2";
        const std::string id = edit ? Console::readLine("请输入公告编号：") : "";
        const auto title = Console::readLine(edit ? "新的公告标题：" : "公告标题：");
        const auto text = Console::readLine(edit ? "新的公告内容：" : "公告内容：");
        if (title.empty() || text.empty() || title.find(',') != std::string::npos ||
            text.find(',') != std::string::npos) {
            std::cout << "标题和内容不能为空，也不能包含英文逗号。\n";
            return;
        }
        if (edit && !pending.modify(id, title, text)) {
            std::cout << "没有找到该公告。\n";
            return;
        }
        if (!edit) pending.add(title, text);
        success = edit ? "公告已修改。" : "公告已发布。";
    } else if (choice == "3") {
        const std::string id = Console::readLine("请输入公告编号：");
        if (!pending.remove(id)) {
            std::cout << "没有找到该公告。\n";
            return;
        }
        success = "公告已删除。";
    } else {
        std::cout << "请输入 0、1、2 或 3。\n";
        return;
    }
    std::string error;
    if (!pending.save(error)) {
        std::cout << "公告未保存，原内容已保留。\n" << error << '\n';
        return;
    }
    announcements_ = std::move(pending);
    std::cout << success << '\n';
}

} // namespace CuoGaoFeng
