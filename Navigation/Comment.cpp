#include "Comment.h"
#include "../Traffic/CsvFile.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>

// 评论管理模块的实现。
namespace CuoGaoFeng {
namespace {

// 把一行 CSV 文本按逗号拆成多个字段。
std::vector<std::string> split(const std::string& line, char delimiter) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, delimiter)) {
        fields.push_back(field);
    }
    return fields;
}

} // namespace

bool CommentManager::load(const std::string& path, std::string& error) {
    // 保存路径并清空旧评论。
    path_ = path;
    comments_.clear();
    std::ifstream input(path);
    if (!input) {
        error = "无法打开评论文件：" + path;
        return false;
    }
    std::string line;
    // 表头用于判断评论文件格式：旧格式有 road 字段，新格式只有 id,text。
    std::getline(input, line);
    const bool legacyFormat = line.find("road") != std::string::npos;
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        const auto fields = split(line, ',');
        if (legacyFormat) {
            // 旧格式：id,road,text，只保留编号和评论内容。
            if (fields.size() >= 3) {
                comments_.push_back({fields[0], fields[2]});
            }
        } else if (fields.size() >= 2) {
            // 新格式：id,text。
            comments_.push_back({fields[0], fields[1]});
        }
    }
    return true;
}

bool CommentManager::save(std::string& error) const {
    // 先把整个文件内容拼到字符串流里，再统一写入文件。
    std::ostringstream output;
    output << "id,text\n";
    for (const auto& comment : comments_) {
        output << comment.id << ',' << comment.text << '\n';
    }
    return saveCsv(path_, output.str(), error);
}

void CommentManager::printAll() const {
    // 显示全部评论。
    std::cout << "\n==================== 校园评论 ====================\n";
    if (comments_.empty()) {
        std::cout << "当前没有评论。\n";
    } else {
        for (const auto& comment : comments_) {
            std::cout << '[' << comment.id << "] " << comment.text << '\n';
        }
    }
    std::cout << "==================================================\n";
}

bool CommentManager::add(const std::string& text) {
    // 找到当前最大编号，新评论编号加一；如果编号不是数字就跳过。
    int nextId = 1;
    for (const auto& comment : comments_) {
        try {
            nextId = std::max(nextId, std::stoi(comment.id) + 1);
        } catch (...) {
        }
    }
    comments_.push_back({std::to_string(nextId), text});
    return true;
}

bool CommentManager::remove(const std::string& id) {
    // remove_if 把要删除的评论移到容器末尾，erase 再真正删除。
    // [&id] 是 lambda 捕获，表示匿名函数里可以直接使用外部的 id。
    const auto oldSize = comments_.size();
    comments_.erase(
        std::remove_if(comments_.begin(), comments_.end(),
                       [&id](const Comment& comment) { return comment.id == id; }),
        comments_.end());
    return comments_.size() != oldSize;
}

} // namespace CuoGaoFeng
