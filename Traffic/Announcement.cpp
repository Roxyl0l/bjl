#include "Announcement.h"
#include "CsvFile.h"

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

bool AnnouncementManager::load(const std::string& path, std::string& error) {
    path_ = path;
    announcements_.clear();
    std::ifstream input(path);
    if (!input) {
        error = "无法打开公告文件：" + path;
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
        announcements_.push_back({fields[0], fields[1], fields[2]});
    }
    return true;
}

bool AnnouncementManager::save(std::string& error) const {
    std::ostringstream output;
    output << "id,title,text\n";
    for (const auto& announcement : announcements_) {
        output << announcement.id << ',' << announcement.title << ','
               << announcement.text << '\n';
    }
    return saveCsv(path_, output.str(), error);
}

void AnnouncementManager::printAll() const {
    std::cout << "\n==================== 公告 ====================\n";
    if (announcements_.empty()) {
        std::cout << "当前没有公告。\n";
    } else {
        for (const auto& announcement : announcements_) {
            std::cout << '[' << announcement.id << "] "
                      << announcement.title << '\n'
                      << "    " << announcement.text << "\n\n";
        }
    }
    std::cout << "==============================================\n";
}

bool AnnouncementManager::add(const std::string& title,
                               const std::string& text) {
    int nextId = 1;
    for (const auto& announcement : announcements_) {
        try {
            nextId = std::max(nextId, std::stoi(announcement.id) + 1);
        } catch (...) {
        }
    }
    announcements_.push_back(
        {std::to_string(nextId), title, text});
    return true;
}

bool AnnouncementManager::modify(const std::string& id,
                                 const std::string& title,
                                 const std::string& text) {
    for (auto& announcement : announcements_) {
        if (announcement.id == id) {
            announcement.title = title;
            announcement.text = text;
            return true;
        }
    }
    return false;
}

bool AnnouncementManager::remove(const std::string& id) {
    const auto oldSize = announcements_.size();
    announcements_.erase(
        std::remove_if(announcements_.begin(), announcements_.end(),
                       [&id](const Announcement& announcement) {
                           return announcement.id == id;
                       }),
        announcements_.end());
    return announcements_.size() != oldSize;
}

void AnnouncementManager::setPath(std::string path) {
    path_ = std::move(path);
}

} // namespace CuoGaoFeng
