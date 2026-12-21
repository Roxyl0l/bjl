#include "Navigation.h"

#include <algorithm>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace CuoGaoFeng {
namespace {

using ObjectiveCost = std::pair<long long, long long>;
using BannedRoads = std::unordered_set<std::string>;

struct QueueState {
    ObjectiveCost cost;
    std::string node;
};

struct QueueCompare {
    bool operator()(const QueueState& left, const QueueState& right) const {
        if (left.cost.first != right.cost.first) {
            return left.cost.first > right.cost.first;
        }
        if (left.cost.second != right.cost.second) {
            return left.cost.second > right.cost.second;
        }
        return left.node > right.node;
    }
};

const RouteStrategy& strategyFor(RoutePreference preference) {
    static const FastestRouteStrategy fastest;
    static const ShortestRouteStrategy shortest;
    static const LeastCrowdedRouteStrategy leastCrowded;
    if (preference == RoutePreference::Fastest) {
        return fastest;
    }
    if (preference == RoutePreference::Shortest) {
        return shortest;
    }
    return leastCrowded;
}

bool sameRoute(const RouteResult& left, const RouteResult& right) {
    return left.nodes == right.nodes && left.roads == right.roads;
}

bool isSelected(const RouteResult& candidate,
                const std::vector<RouteResult>& selected) {
    for (std::size_t i = 0; i < selected.size(); ++i) {
        if (sameRoute(candidate, selected[i])) {
            return true;
        }
    }
    return false;
}

RouteResult findRouteInternal(
    const CampusMap& map, const TrafficService& traffic,
    const std::string& startPlace, const std::string& destinationPlace,
    const TrafficSnapshot& snapshot, const RouteStrategy& strategy,
    const BannedRoads& bannedRoads) {
    RouteResult result;
    const Place* start = map.findPlace(startPlace);
    const Place* destination = map.findPlace(destinationPlace);
    if (!start || !destination) {
        result.error = "起点或终点不存在，请使用地图中的地点编号";
        return result;
    }

    result.startPlace = start->id;
    result.destinationPlace = destination->id;

    std::priority_queue<QueueState, std::vector<QueueState>, QueueCompare> queue;
    std::unordered_map<std::string, ObjectiveCost> best;
    std::unordered_map<std::string, std::string> previous;
    std::unordered_map<std::string, std::string> previousRoad;
    std::unordered_set<std::string> targetEntries(destination->entryNodes.begin(),
                                                  destination->entryNodes.end());

    const ObjectiveCost zero(0, 0);
    for (std::size_t i = 0; i < start->entryNodes.size(); ++i) {
        const std::string& entry = start->entryNodes[i];
        best[entry] = zero;
        queue.push(QueueState{zero, entry});
    }

    std::string reached;
    while (!queue.empty()) {
        const QueueState state = queue.top();
        queue.pop();
        const auto bestIt = best.find(state.node);
        if (bestIt == best.end() || state.cost != bestIt->second) {
            continue;
        }
        if (targetEntries.find(state.node) != targetEntries.end()) {
            reached = state.node;
            break;
        }

        const std::vector<Neighbor> neighbors = map.neighbors(state.node);
        for (std::size_t i = 0; i < neighbors.size(); ++i) {
            const Neighbor& neighbor = neighbors[i];
            if (bannedRoads.find(neighbor.roadId) != bannedRoads.end()) {
                continue;
            }
            const Road* road = map.findRoad(neighbor.roadId);
            if (!road || !road->isOpen()) {
                continue;
            }
            const int penalty = NavigationService::penaltyFor(
                traffic.levelAt(snapshot, neighbor.nodeId));
            const ObjectiveCost edge = strategy.cost(neighbor.meters, penalty);
            const ObjectiveCost candidate(
                state.cost.first + edge.first,
                state.cost.second + edge.second);
            const auto old = best.find(neighbor.nodeId);
            if (old == best.end() || candidate < old->second) {
                best[neighbor.nodeId] = candidate;
                previous[neighbor.nodeId] = state.node;
                previousRoad[neighbor.nodeId] = neighbor.roadId;
                queue.push(QueueState{candidate, neighbor.nodeId});
            }
        }
    }

    if (reached.empty()) {
        result.error = "当前开放道路无法连接起点和终点";
        return result;
    }

    std::vector<std::string> reversedNodes;
    std::vector<std::string> reversedRoads;
    std::string current = reached;
    while (true) {
        reversedNodes.push_back(current);
        const auto previousIt = previous.find(current);
        if (previousIt == previous.end()) {
            break;
        }
        reversedRoads.push_back(previousRoad.at(current));
        current = previousIt->second;
    }
    std::reverse(reversedNodes.begin(), reversedNodes.end());
    std::reverse(reversedRoads.begin(), reversedRoads.end());

    result.reachable = true;
    result.startEntry = reversedNodes.front();
    result.destinationEntry = reversedNodes.back();
    result.nodes = reversedNodes;
    result.roads = reversedRoads;

    for (std::size_t i = 0; i < result.roads.size(); ++i) {
        const Road* road = map.findRoad(result.roads[i]);
        if (road) {
            result.distanceMeters += road->meters();
        }
    }
    for (std::size_t i = 1; i < result.nodes.size(); ++i) {
        result.congestionPenalty += NavigationService::penaltyFor(
            traffic.levelAt(snapshot, result.nodes[i]));
    }
    const long long timeTenths =
        static_cast<long long>(result.distanceMeters) * 8 +
        static_cast<long long>(result.congestionPenalty) * 10;
    result.travelTimeSeconds = static_cast<int>((timeTenths + 5) / 10);
    return result;
}

void considerCandidate(const RouteResult& candidate,
                       const std::vector<RouteResult>& selected,
                       const RouteStrategy& strategy,
                       RouteResult& best) {
    if (!candidate.reachable || isSelected(candidate, selected)) {
        return;
    }
    if (!best.reachable || strategy.better(candidate, best)) {
        best = candidate;
    }
}

RouteResult findBestDistinctRoute(
    const CampusMap& map, const TrafficService& traffic,
    const std::string& startPlace, const std::string& destinationPlace,
    const TrafficSnapshot& snapshot, const RouteStrategy& strategy,
    const std::vector<RouteResult>& selected) {
    if (selected.empty()) {
        return findRouteInternal(map, traffic, startPlace, destinationPlace,
                                 snapshot, strategy, BannedRoads());
    }

    RouteResult best;
    if (selected.size() == 1) {
        for (std::size_t i = 0; i < selected[0].roads.size(); ++i) {
            BannedRoads banned;
            banned.insert(selected[0].roads[i]);
            considerCandidate(
                findRouteInternal(map, traffic, startPlace, destinationPlace,
                                  snapshot, strategy, banned),
                selected, strategy, best);
        }
    } else {
        for (std::size_t i = 0; i < selected[0].roads.size(); ++i) {
            for (std::size_t j = 0; j < selected[1].roads.size(); ++j) {
                BannedRoads banned;
                banned.insert(selected[0].roads[i]);
                banned.insert(selected[1].roads[j]);
                considerCandidate(
                    findRouteInternal(map, traffic, startPlace,
                                      destinationPlace, snapshot, strategy,
                                      banned),
                    selected, strategy, best);
            }
        }
    }
    if (!best.reachable && best.error.empty()) {
        best.error = "没有找到与已有方案不同的可行路线";
    }
    return best;
}

} // namespace

const char* FastestRouteStrategy::name() const {
    return "时间最短";
}

std::pair<long long, long long> FastestRouteStrategy::cost(
    int meters, int penalty) const {
    // 步行速度按 1.25 米/秒估算：1 米 = 0.8 秒 = 8 个 0.1 秒单位。
    return std::pair<long long, long long>(
        static_cast<long long>(meters) * 8 +
            static_cast<long long>(penalty) * 10,
        meters);
}

bool FastestRouteStrategy::better(const RouteResult& candidate,
                                  const RouteResult& current) const {
    if (candidate.travelTimeSeconds != current.travelTimeSeconds) {
        return candidate.travelTimeSeconds < current.travelTimeSeconds;
    }
    if (candidate.congestionPenalty != current.congestionPenalty) {
        return candidate.congestionPenalty < current.congestionPenalty;
    }
    return candidate.distanceMeters < current.distanceMeters;
}

const char* ShortestRouteStrategy::name() const {
    return "道路长度最短";
}

std::pair<long long, long long> ShortestRouteStrategy::cost(
    int meters, int penalty) const {
    return std::pair<long long, long long>(meters, penalty);
}

bool ShortestRouteStrategy::better(const RouteResult& candidate,
                                   const RouteResult& current) const {
    if (candidate.distanceMeters != current.distanceMeters) {
        return candidate.distanceMeters < current.distanceMeters;
    }
    if (candidate.congestionPenalty != current.congestionPenalty) {
        return candidate.congestionPenalty < current.congestionPenalty;
    }
    return candidate.travelTimeSeconds < current.travelTimeSeconds;
}

const char* LeastCrowdedRouteStrategy::name() const {
    return "最不拥挤";
}

std::pair<long long, long long> LeastCrowdedRouteStrategy::cost(
    int meters, int penalty) const {
    return std::pair<long long, long long>(penalty, meters);
}

bool LeastCrowdedRouteStrategy::better(const RouteResult& candidate,
                                       const RouteResult& current) const {
    if (candidate.congestionPenalty != current.congestionPenalty) {
        return candidate.congestionPenalty < current.congestionPenalty;
    }
    if (candidate.distanceMeters != current.distanceMeters) {
        return candidate.distanceMeters < current.distanceMeters;
    }
    return candidate.travelTimeSeconds < current.travelTimeSeconds;
}

NavigationService::NavigationService(const CampusMap& map,
                                     const TrafficService& traffic)
    : map_(map), traffic_(traffic) {}

int NavigationService::penaltyFor(CongestionLevel level) {
    switch (level) {
    case CongestionLevel::Clear:
        return 0;
    case CongestionLevel::Normal:
        return 30;
    case CongestionLevel::Crowded:
        return 100;
    }
    return 0;
}

const char* NavigationService::preferenceName(RoutePreference preference) {
    return strategyFor(preference).name();
}

RouteResult NavigationService::findRoute(
    const std::string& startPlace, const std::string& destinationPlace,
    const TrafficSnapshot& snapshot, RoutePreference preference) const {
    return findRouteInternal(map_, traffic_, startPlace, destinationPlace,
                             snapshot, strategyFor(preference), BannedRoads());
}

RouteAdvice NavigationService::recommendRoutes(
    const std::string& startPlace, const std::string& destinationPlace,
    const TrafficSnapshot& snapshot) const {
    RouteAdvice advice;
    advice.routes[0] = findRouteInternal(
        map_, traffic_, startPlace, destinationPlace, snapshot,
        strategyFor(advice.preferences[0]), BannedRoads());
    if (!advice.routes[0].reachable) {
        return advice;
    }

    std::vector<RouteResult> selected;
    selected.push_back(advice.routes[0]);
    for (std::size_t i = 1; i < advice.routes.size(); ++i) {
        advice.routes[i] = findBestDistinctRoute(
            map_, traffic_, startPlace, destinationPlace, snapshot,
            strategyFor(advice.preferences[i]), selected);
        if (advice.routes[i].reachable) {
            selected.push_back(advice.routes[i]);
        }
    }

    for (std::size_t i = 0; i < advice.routes.size(); ++i) {
        const RouteResult& route = advice.routes[i];
        if (!route.reachable) {
            continue;
        }
        if (advice.recommended < 0 ||
            strategyFor(RoutePreference::Fastest)
                .better(route, advice.routes[advice.recommended])) {
            advice.recommended = static_cast<int>(i);
        }
    }
    return advice;
}

} // namespace CuoGaoFeng
