#pragma once

#include "../Map/CampusMap.h"
#include "Student.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace CuoGaoFeng {

enum class CongestionLevel {
    Clear = 0,
    Normal = 1,
    Crowded = 2
};

struct TrafficSnapshot {
    std::string inputTime;
    std::string slotName;
    int slotIndex = -1;
    std::unordered_map<std::string, int> junctionCounts;
    std::unordered_map<std::string, CongestionLevel> levels;
};

class TrafficService {
public:
    bool loadSchedule(const std::string& path, std::string& error);

    static int parseTime(const std::string& text);
    static int slotForTime(int minutes);
    static std::string slotName(int slot);
    static const char* levelName(CongestionLevel level);
    static int levelCode(CongestionLevel level);

    bool buildSnapshot(const CampusMap& map, const std::string& timeText,
                       TrafficSnapshot& snapshot, std::string& error) const;

    int countAt(const TrafficSnapshot& snapshot,
                const std::string& junctionNode) const;
    CongestionLevel levelAt(const TrafficSnapshot& snapshot,
                            const std::string& junctionNode) const;
    std::unordered_map<std::string, int> levelCodes(
        const TrafficSnapshot& snapshot) const;
    const StudentSchedule& schedule() const;

private:
    StudentSchedule schedule_;
};

} // namespace CuoGaoFeng
