// 管理端人流与公告模块的实现：
// 负责加载课表/公告文件、按时间显示道路拥挤情况，以及公告管理菜单。

#include "TrafficModule.h"
#include "../Map/Console.h"
#include "../Map/MapModule.h"

#include <iostream>
#include <utility>


// 加载数据目录中的课表文件和公告文件。
// 参数 directory：数据目录；error：失败时写入错误原因。
// 返回：true 表示两个文件都加载成功；任何一个失败都返回 false。
// 这里用 && 连接两次加载：课表加载失败时不会继续加载公告。
bool TrafficModule::load(const std::string& directory, std::string& error) {
    return traffic_.loadSchedule(directory + "/schedule.txt", error) &&
           announcements_.load(directory + "/announcements.txt", error);
}

// 查询某个时间的道路拥挤情况，并在地图上显示。
// 参数 campus：校园地图模块，提供路网图和地图显示对象。
// 主要步骤：读取时间 -> 生成人流快照 -> 清屏 -> 打印时间/时段标题 -> 让地图按拥堵等级着色。
void TrafficModule::showTrafficForTime(const MapModule& campus) const {
    // 读取用户输入的时间（HH:MM，也接受中文冒号）。
    const std::string time = Console::readLine("请输入时间（HH:MM，也支持 HH：MM）：");
    // 用当前时间和课表生成人流快照。
    TrafficSnapshot snapshot;
    std::string error;
    if (!traffic_.buildSnapshot(campus.graph(), time, snapshot, error)) {
        // 生成失败时打印原因并返回。
        std::cout << error << '\n';
        return;
    }
    // 成功后再清屏并显示结果，避免错误信息被清掉。
    Console::clear();
    std::cout << snapshot.time << "  " << snapshot.slotName << "  道路拥挤情况\n";
    // 把每个路口的拥堵等级编码交给地图模块，由地图负责着色显示。
    campus.display().printCongestionMap(campus.graph(), traffic_.levelCodes(snapshot));
}

// 显示全部公告（直接复用公告管理器的打印功能）。
void TrafficModule::showAnnouncements() const {
    announcements_.printAll();
}

std::vector<Announcement> TrafficModule::recentAnnouncements(
    std::size_t count) const {
    return announcements_.latest(count);
}

// 公告管理菜单：显示公告和操作选项，读取用户选择后交给 changeAnnouncement() 处理。
// 输入流失效或用户选择 0 时直接返回。
void TrafficModule::manageAnnouncements() {
    // 先显示当前全部公告。
    announcements_.printAll();
    // 显示操作菜单。
    std::cout << "[1] 发布公告  [2] 修改公告  [3] 删除公告  [0] 返回\n";
    const std::string choice = Console::readLine("请选择：");
    // 输入流失效（例如 Ctrl+Z）或用户选择 0 时退出菜单。
    if (!std::cin || choice == "0") {
        return;
    }
    // 选好操作后清屏，再执行具体的增删改。
    Console::clear();
    changeAnnouncement(choice);
    // 等待用户按回车，再回到管理端菜单。
    Console::waitForEnter("按回车键返回管理端菜单……");
}

// 根据用户选择执行一次公告操作并保存。
// 参数 choice：菜单项，"1" 发布、"2" 修改、"3" 删除。
// 主要步骤：复制一份公告列表 -> 在副本上修改 -> 保存成功后再替换原列表。
// 先在副本上操作，保存失败时原公告内容不会丢失。
void TrafficModule::changeAnnouncement(const std::string& choice) {
    // 复制一份当前公告列表，所有修改都先在副本上进行。
    auto pending = announcements_;
    std::string message;
    // 1 和 2 都要输入标题和正文，区别是修改还需要输入公告编号。
    if (choice == "1" || choice == "2") {
        // 判断当前是修改（choice == "2"）还是发布。
        const bool edit = choice == "2";
        // 修改时先读取要修改的公告编号，发布时编号由系统自动生成。
        const std::string id = edit ? Console::readLine("请输入公告编号：") : "";
        // 读取标题和正文。
        const auto title = Console::readLine(edit ? "新的公告标题：" : "公告标题：");
        const auto text = Console::readLine(edit ? "新的公告内容：" : "公告内容：");
        // 标题和正文不能为空，也不能包含英文逗号（TXT 文件用逗号分隔字段）。
        if (title.empty() || text.empty() || title.find(',') != std::string::npos ||
            text.find(',') != std::string::npos) {
            std::cout << "标题和内容不能为空，也不能包含英文逗号。\n";
            return;
        }
        // 修改时按编号查找公告，找不到就提示并放弃本次操作。
        if (edit && !pending.modify(id, title, text)) {
            std::cout << "没有找到该公告。\n";
            return;
        }
        // 发布时自动生成新编号并追加到副本中。
        if (!edit) pending.add(title, text);
        message = edit ? "公告已修改。" : "公告已发布。";
    } else if (choice == "3") {
        // 删除：按用户输入的编号删除公告。
        const std::string id = Console::readLine("请输入公告编号：");
        if (!pending.remove(id)) {
            std::cout << "没有找到该公告。\n";
            return;
        }
        message = "公告已删除。";
    } else {
        // 其他输入都视为无效菜单项。
        std::cout << "请输入 0、1、2 或 3。\n";
        return;
    }
    // 保存到文件：只有保存成功，才用修改后的副本替换正式列表。
    std::string error;
    if (!pending.save(error)) {
        // 保存失败时提示并保留原公告内容（announcements_ 没有被修改）。
        std::cout << "公告未保存，原内容已保留。\n" << error << '\n';
        return;
    }
    // 保存成功后，用修改后的副本替换当前公告列表。
    announcements_ = std::move(pending);
    std::cout << message << '\n';
}
