#include "Traffic.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>

namespace CuoGaoFeng {
namespace {

std::string trim(std::string value) {
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) {
        value.pop_back();
    }
    std::size_t start = 0;
    while (start < value.size() &&
           std::isspace(static_cast<unsigned char>(value[start]))) {
        ++start;
    }
    return value.substr(start);
}

} // namespace

bool TrafficService::loadSchedule(const std::string& path, std::string& error) {
    return schedule_.load(path, error);
}

int TrafficService::parseTime(const std::string& text) {
    const std::string value = trim(text);
    if (value.size() != 5 || value[2] != ':') {
        return -1;
    }
    if (!std::isdigit(static_cast<unsigned char>(value[0])) ||
        !std::isdigit(static_cast<unsigned char>(value[1])) ||
        !std::isdigit(static_cast<unsigned char>(value[3])) ||
        !std::isdigit(static_cast<unsigned char>(value[4]))) {
        return -1;
    }
    const int hour = std::stoi(value.substr(0, 2));
    const int minute = std::stoi(value.substr(3, 2));
    if (hour < 0 || hour > 23 || minute < 0 || minute > 59) {
        return -1;
    }
    return hour * 60 + minute;
}

int TrafficService::slotForTime(int minutes) {
    if (minutes >= 7 * 60 && minutes < 8 * 60) {
        return 0;
    }
    if (minutes >= 8 * 60 && minutes < 11 * 60 + 30) {
        return 1;
    }
    if (minutes >= 11 * 60 + 30 && minutes < 13 * 60 + 30) {
        return 2;
    }
    if (minutes >= 13 * 60 + 30 && minutes < 17 * 60) {
        return 3;
    }
    if (minutes >= 17 * 60 && minutes <= 22 * 60) {
        return 4;
    }
    return -1;
}

std::string TrafficService::slotName(int slot) {
    switch (slot) {
    case 0:
        return "T1 早上（07:00-08:00）";
    case 1:
        return "T2 上午（08:00-11:30）";
    case 2:
        return "T3 中午（11:30-13:30）";
    case 3:
        return "T4 下午（13:30-17:00）";
    case 4:
        return "T5 晚上（17:00-22:00）";
    default:
        return "无课表时间段";
    }
}

const char* TrafficService::levelName(CongestionLevel level) {
    switch (level) {
    case CongestionLevel::Clear:
        return "畅通";
    case CongestionLevel::Normal:
        return "一般";
    case CongestionLevel::Crowded:
        return "拥挤";
    }
    return "未知";
}

int TrafficService::levelCode(CongestionLevel level) {
    return static_cast<int>(level);
}

bool TrafficService::buildSnapshot(const CampusMap& map,
                                   const std::string& timeText,
                                   TrafficSnapshot& snapshot,
                                   std::string& error) const {
    const int minutes = parseTime(timeText);
    if (minutes < 0) {
        error = "时间格式应为 HH:MM，例如 11:30";
        return false;
    }
    const int slot = slotForTime(minutes);
    if (slot < 0) {
        error = "当前版本只统计 07:00 到 22:00 的五个时间段";
        return false;
    }

    snapshot = {};
    snapshot.inputTime = timeText;
    snapshot.slotIndex = slot;
    snapshot.slotName = slotName(slot);

    for (const Student& student : schedule_.students()) {
        const std::string& placeId = student.locationAt(slot);
        const Place* place = map.findPlace(placeId);
        if (!place) {
            continue;
        }
        ++snapshot.junctionCounts[place->junctionNode];
    }

    // 阈值随实际后台学生数量动态变化，至少保留 4/8 的保底值。
    const long long totalStudents =
        static_cast<long long>(schedule_.students().size());
    const int normalThreshold = static_cast<int>(
        std::max<long long>(4, (totalStudents * 4 + 29) / 30));
    const int crowdedThreshold = static_cast<int>(
        std::max<long long>(8, (totalStudents * 8 + 29) / 30));

    for (const auto& pair : snapshot.junctionCounts) {
        const int count = pair.second;
        CongestionLevel level = CongestionLevel::Clear;
        if (count >= crowdedThreshold) {
            level = CongestionLevel::Crowded;
        } else if (count >= normalThreshold) {
            level = CongestionLevel::Normal;
        }
        snapshot.levels[pair.first] = level;
    }

    // 让没有学生经过的节点也有明确的畅通状态，便于绘图和管理端展示。
    for (const Node* node : map.allNodes()) {
        if (snapshot.levels.find(node->id) == snapshot.levels.end()) {
            snapshot.levels[node->id] = CongestionLevel::Clear;
            snapshot.junctionCounts[node->id] = 0;
        }
    }
    return true;
}

int TrafficService::countAt(const TrafficSnapshot& snapshot,
                            const std::string& junctionNode) const {
    const auto it = snapshot.junctionCounts.find(junctionNode);
    return it == snapshot.junctionCounts.end() ? 0 : it->second;
}

CongestionLevel TrafficService::levelAt(
    const TrafficSnapshot& snapshot, const std::string& junctionNode) const {
    const auto it = snapshot.levels.find(junctionNode);
    return it == snapshot.levels.end() ? CongestionLevel::Clear : it->second;
}

std::unordered_map<std::string, int> TrafficService::levelCodes(
    const TrafficSnapshot& snapshot) const {
    std::unordered_map<std::string, int> result;
    for (const auto& pair : snapshot.levels) {
        result[pair.first] = levelCode(pair.second);
    }
    return result;
}

const StudentSchedule& TrafficService::schedule() const {
    return schedule_;
}

} // namespace CuoGaoFeng
