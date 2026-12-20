#include "Comment.h"
#include "../Traffic/CsvFile.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>

namespace CuoGaoFeng {
namespace {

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
    path_ = path;
    comments_.clear();
    std::ifstream input(path);
    if (!input) {
        error = "无法打开评论文件：" + path;
        return false;
    }
    std::string line;
    std::getline(input, line);
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        const auto fields = split(line, ',');
        if (fields.size() < 3) {
            continue;
        }
        comments_.push_back({fields[0], fields[1], fields[2]});
    }
    return true;
}

bool CommentManager::save(std::string& error) const {
    std::ostringstream output;
    output << "id,road,text\n";
    for (const auto& comment : comments_) {
        output << comment.id << ',' << comment.roadId << ',' << comment.text
               << '\n';
    }
    return saveCsv(path_, output.str(), error);
}

void CommentManager::printForRoad(const std::string& roadId) const {
    std::cout << "\n道路 " << roadId << " 的评论\n";
    bool found = false;
    for (const auto& comment : comments_) {
        if (comment.roadId == roadId) {
            found = true;
            std::cout << '[' << comment.id << "] " << comment.text << '\n';
        }
    }
    if (!found) {
        std::cout << "暂无评论。\n";
    }
}

void CommentManager::printAll() const {
    std::cout << "\n==================== 全部评论 ====================\n";
    if (comments_.empty()) {
        std::cout << "当前没有评论。\n";
    } else {
        for (const auto& comment : comments_) {
            std::cout << '[' << comment.id << "] 道路 " << comment.roadId
                      << "：" << comment.text << '\n';
        }
    }
    std::cout << "==================================================\n";
}

bool CommentManager::add(const std::string& roadId, const std::string& text) {
    int nextId = 1;
    for (const auto& comment : comments_) {
        try {
            nextId = std::max(nextId, std::stoi(comment.id) + 1);
        } catch (...) {
        }
    }
    comments_.push_back({std::to_string(nextId), roadId, text});
    return true;
}

bool CommentManager::remove(const std::string& id) {
    const auto oldSize = comments_.size();
    comments_.erase(
        std::remove_if(comments_.begin(), comments_.end(),
                       [&id](const Comment& comment) { return comment.id == id; }),
        comments_.end());
    return comments_.size() != oldSize;
}

} // namespace CuoGaoFeng
