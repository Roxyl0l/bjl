// 公告模块的实现：
// 公告以 CSV 文本保存，每行格式为 id,title,text；
// 本文件实现公告的读取、保存、显示，以及发布、修改、删除。

#include "Announcement.h"
#include "CsvFile.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>


// 本文件内部使用的辅助函数。

// 按分隔符把一行拆成多个字段。
// 参数 line：待拆分的行；delimiter：分隔符（公告文件使用英文逗号 ','）。
// 返回：字段列表。这里不会去掉字段首尾空白，也不会补行尾空字段。
static std::vector<std::string> split(const std::string& line, char delimiter) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, delimiter)) {
        fields.push_back(field);
    }
    return fields;
}


// 从公告 CSV 文件加载全部公告。
// 参数 path：公告文件路径；error：失败时写入错误原因。
// 返回：true 表示读取成功；false 表示文件打不开。
// 主要步骤：
//   1. 记录文件路径并清空旧公告；
//   2. 打开文件，跳过第一行表头；
//   3. 逐行读取，字段不少于 3 个才保存为一条公告，不完整的行直接跳过。
bool AnnouncementManager::load(const std::string& path, std::string& error) {
    // 记录路径，之后 save() 会把公告写回同一个文件。
    path_ = path;
    // 清空内存中的旧公告，避免和新文件内容混在一起。
    announcements_.clear();
    std::ifstream input(path);
    // 文件打不开时给出提示并返回失败。
    if (!input) {
        error = "无法打开公告文件：" + path;
        return false;
    }
    std::string line;
    // 第一行是表头 id,title,text，直接读取并丢弃。
    std::getline(input, line);
    // 从第二行开始逐行读取公告。
    while (std::getline(input, line)) {
        // 跳过空行。
        if (line.empty()) {
            continue;
        }
        // 按英文逗号拆分字段；字段不足 3 个说明这一行不完整，跳过。
        const auto fields = split(line, ',');
        if (fields.size() < 3) {
            continue;
        }
        // 用前 3 个字段创建一条公告：编号、标题、正文。
        announcements_.push_back({fields[0], fields[1], fields[2]});
    }
    return true;
}

// 把全部公告保存到公告文件。
// 参数 error：失败时写入错误原因；返回：true 表示保存成功。
// 主要步骤：先在内存中拼出“表头 + 每条公告一行”的文本，再交给 saveCsv() 写文件。
// 注意：标题和正文中不能包含英文逗号和换行，否则文件格式会被打乱。
bool AnnouncementManager::save(std::string& error) const {
    // 用字符串流先拼出完整的文件内容。
    std::ostringstream output;
    // 第一行是 CSV 表头。
    output << "id,title,text\n";
    // 每条公告占一行，字段之间用英文逗号分隔。
    for (const auto& announcement : announcements_) {
        output << announcement.id << ',' << announcement.title << ','
               << announcement.text << '\n';
    }
    // 统一交给 saveCsv() 写入文件。
    return saveCsv(path_, output.str(), error);
}

// 在控制台打印全部公告：
// 有公告时显示“[编号] 标题”和缩进的正文；没有公告时给出提示。
void AnnouncementManager::printAll() const {
    std::cout << "\n==================== 公告 ====================\n";
    // 公告列表为空时显示提示。
    if (announcements_.empty()) {
        std::cout << "当前没有公告。\n";
    } else {
        // 逐条打印编号、标题和正文。
        for (const auto& announcement : announcements_) {
            std::cout << '[' << announcement.id << "] "
                      << announcement.title << '\n'
                      << "    " << announcement.text << "\n\n";
        }
    }
    std::cout << "==============================================\n";
}

std::vector<Announcement> AnnouncementManager::latest(std::size_t count) const {
    std::vector<Announcement> result;
    // 公告按加入顺序保存在 vector 末尾，所以从后往前取就是最新公告。
    for (std::size_t i = 0; i < announcements_.size() && i < count; ++i) {
        result.push_back(announcements_[announcements_.size() - 1 - i]);
    }
    return result;
}

// 发布一条新公告，自动生成新编号。
// 参数 title/text：公告标题和正文；返回：true（当前实现总是成功）。
// 编号规则：从 1 开始，取现有数字编号的最大值加 1；不是数字的编号会被忽略。
bool AnnouncementManager::add(const std::string& title,
                               const std::string& text) {
    // 新编号从 1 开始，保证空列表时第一条公告编号为 1。
    int nextId = 1;
    // 遍历现有公告，找出最大的数字编号。
    for (const auto& announcement : announcements_) {
        try {
            // 现有编号能转成整数时，用“编号 + 1”更新 nextId。
            nextId = std::max(nextId, std::stoi(announcement.id) + 1);
        } catch (...) {
            // 编号不是数字（例如 A1）时忽略，不影响继续计算。
        }
    }
    // 用计算出的新编号追加一条公告，并返回成功。
    announcements_.push_back(
        {std::to_string(nextId), title, text});
    return true;
}

// 按编号修改一条公告的标题和正文。
// 参数 id：要修改的公告编号；title/text：新的标题和正文。
// 返回：true 表示找到并修改成功；false 表示没有该编号的公告。
bool AnnouncementManager::modify(const std::string& id,
                                 const std::string& title,
                                 const std::string& text) {
    // 遍历公告列表，按编号查找。
    for (auto& announcement : announcements_) {
        if (announcement.id == id) {
            // 找到后替换标题和正文，并立即返回成功。
            announcement.title = title;
            announcement.text = text;
            return true;
        }
    }
    // 遍历结束仍未找到，返回失败。
    return false;
}

// 按编号删除公告。
// 参数 id：要删除的公告编号；返回：true 表示找到并删除成功。
// 实现：先把要删除的元素移到末尾，再真正从列表里移除它们。
bool AnnouncementManager::remove(const std::string& id) {
    // 记录删除前的数量，用来判断是否真的删除了公告。
    const auto oldSize = announcements_.size();
    // remove_if 把编号匹配的公告移到末尾，erase 再把这些元素从列表中删掉。
    announcements_.erase(
        std::remove_if(announcements_.begin(), announcements_.end(),
                       [&id](const Announcement& announcement) {
                           return announcement.id == id;
                       }),
        announcements_.end());
    // 数量比删除前少，说明确实找到了对应公告。
    return announcements_.size() != oldSize;
}

// 设置公告文件路径，后续 save() 会写到这个路径。
void AnnouncementManager::setPath(std::string path) {
    path_ = std::move(path);
}
