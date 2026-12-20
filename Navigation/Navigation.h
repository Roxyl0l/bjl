#pragma once

#include "../Map/CampusMap.h"
#include "../Traffic/Traffic.h"

#include <string>
#include <vector>

namespace CuoGaoFeng {

struct RouteResult {
    bool reachable = false;
    std::string error;
    std::string startPlace;
    std::string destinationPlace;
    std::string startEntry;
    std::string destinationEntry;
    std::vector<std::string> nodes;
    std::vector<std::string> roads;
    int distanceMeters = 0;
    int congestionPenalty = 0;
    int totalCost = 0;
};

class NavigationService {
public:
    NavigationService(const CampusMap& map, const TrafficService& traffic);

    RouteResult findRoute(const std::string& startPlace,
                          const std::string& destinationPlace,
                          const TrafficSnapshot& snapshot) const;

    static int penaltyFor(CongestionLevel level);
    static std::string formatRouteNodes(const CampusMap& map,
                                        const RouteResult& route);

private:
    const CampusMap& map_;
    const TrafficService& traffic_;
};

} // namespace CuoGaoFeng
