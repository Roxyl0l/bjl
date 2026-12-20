#pragma once

#include "CampusMap.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace CuoGaoFeng {

class MapDisplay {
public:
    bool load(const std::string& mapPath, std::string& error);

    void printFullMap() const;
    void printRouteMap(const CampusMap& map,
                       const std::vector<std::string>& routeNodes,
                       const std::unordered_map<std::string, int>& congestionLevels) const;
    void printCongestionMap(
        const CampusMap& map,
        const std::unordered_map<std::string, int>& congestionLevels) const;

private:
    struct OverlayResult {
        std::vector<std::string> lines;
        std::vector<std::vector<unsigned char>> roles;
    };

    std::vector<std::string> originalLines_;

    void printLines(const std::vector<std::string>& lines,
                    const std::vector<std::vector<unsigned char>>* roles = nullptr,
                    bool allowRotation = true, bool congestionMap = false) const;
    OverlayResult rotateClockwise(
        const std::vector<std::string>& lines,
        const std::vector<std::vector<unsigned char>>* roles) const;
    OverlayResult overlay(
        const CampusMap& map,
        const std::vector<std::string>& routeNodes,
        const std::unordered_map<std::string, int>& congestionLevels) const;
    static bool paintable(char value);
};

} // namespace CuoGaoFeng
