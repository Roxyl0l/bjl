#pragma once

#include "../Map/CampusMap.h"
#include "../Traffic/Traffic.h"

#include <array>
#include <string>
#include <utility>
#include <vector>

namespace CuoGaoFeng {

enum class RoutePreference {
    Fastest = 0,
    Shortest = 1,
    LeastCrowded = 2
};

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
    int travelTimeSeconds = 0;
};

// 三种选路目标用同一个接口表示，具体计算由派生类完成。
class RouteStrategy {
public:
    virtual ~RouteStrategy() {}
    virtual const char* name() const = 0;
    virtual std::pair<long long, long long> cost(int meters,
                                                  int penalty) const = 0;
    virtual bool better(const RouteResult& candidate,
                        const RouteResult& current) const = 0;
};

class FastestRouteStrategy : public RouteStrategy {
public:
    const char* name() const;
    std::pair<long long, long long> cost(int meters, int penalty) const;
    bool better(const RouteResult& candidate,
                const RouteResult& current) const;
};

class ShortestRouteStrategy : public RouteStrategy {
public:
    const char* name() const;
    std::pair<long long, long long> cost(int meters, int penalty) const;
    bool better(const RouteResult& candidate,
                const RouteResult& current) const;
};

class LeastCrowdedRouteStrategy : public RouteStrategy {
public:
    const char* name() const;
    std::pair<long long, long long> cost(int meters, int penalty) const;
    bool better(const RouteResult& candidate,
                const RouteResult& current) const;
};

struct RouteAdvice {
    std::array<RoutePreference, 3> preferences{
        RoutePreference::Fastest,
        RoutePreference::Shortest,
        RoutePreference::LeastCrowded};
    std::array<RouteResult, 3> routes;
    int recommended = -1;
};

class NavigationService {
public:
    NavigationService(const CampusMap& map, const TrafficService& traffic);

    RouteResult findRoute(const std::string& startPlace,
                          const std::string& destinationPlace,
                          const TrafficSnapshot& snapshot,
                          RoutePreference preference) const;
    RouteAdvice recommendRoutes(const std::string& startPlace,
                                const std::string& destinationPlace,
                                const TrafficSnapshot& snapshot) const;

    static int penaltyFor(CongestionLevel level);
    static const char* preferenceName(RoutePreference preference);

private:
    const CampusMap& map_;
    const TrafficService& traffic_;
};

} // namespace CuoGaoFeng
