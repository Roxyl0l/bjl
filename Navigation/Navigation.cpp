#include "Navigation.h"

#include <algorithm>
#include <queue>
#include <unordered_map>
#include <unordered_set>

namespace CuoGaoFeng {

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

RouteResult NavigationService::findRoute(
    const std::string& startPlace, const std::string& destinationPlace,
    const TrafficSnapshot& snapshot) const {
    RouteResult result;
    const Place* start = map_.findPlace(startPlace);
    const Place* destination = map_.findPlace(destinationPlace);
    if (!start || !destination) {
        result.error = "起点或终点不存在，请使用地图中的地点编号";
        return result;
    }

    result.startPlace = start->id;
    result.destinationPlace = destination->id;

    using QueueItem = std::pair<int, std::string>;
    std::priority_queue<QueueItem, std::vector<QueueItem>,
                        std::greater<QueueItem>>
        queue;
    std::unordered_map<std::string, int> distance;
    std::unordered_map<std::string, std::string> previous;
    std::unordered_map<std::string, std::string> previousRoad;
    std::unordered_set<std::string> targetEntries(destination->entryNodes.begin(),
                                                  destination->entryNodes.end());

    for (const std::string& entry : start->entryNodes) {
        distance[entry] = 0;
        queue.emplace(0, entry);
    }

    std::string reached;
    while (!queue.empty()) {
        const auto [currentCost, current] = queue.top();
        queue.pop();
        const auto distanceIt = distance.find(current);
        if (distanceIt == distance.end() || currentCost != distanceIt->second) {
            continue;
        }
        if (targetEntries.find(current) != targetEntries.end()) {
            reached = current;
            break;
        }

        for (const Neighbor& neighbor : map_.neighbors(current)) {
            const Road* road = map_.findRoad(neighbor.roadId);
            if (!road || !road->isOpen()) {
                continue;
            }
            const CongestionLevel level =
                traffic_.levelAt(snapshot, neighbor.nodeId);
            const int newCost =
                currentCost + neighbor.meters + penaltyFor(level);
            const auto old = distance.find(neighbor.nodeId);
            if (old == distance.end() || newCost < old->second) {
                distance[neighbor.nodeId] = newCost;
                previous[neighbor.nodeId] = current;
                previousRoad[neighbor.nodeId] = neighbor.roadId;
                queue.emplace(newCost, neighbor.nodeId);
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
    result.nodes = std::move(reversedNodes);
    result.roads = std::move(reversedRoads);
    result.totalCost = distance.at(reached);

    for (const std::string& roadId : result.roads) {
        const Road* road = map_.findRoad(roadId);
        if (road) {
            result.distanceMeters += road->meters();
        }
    }
    result.congestionPenalty = result.totalCost - result.distanceMeters;
    return result;
}

std::string NavigationService::formatRouteNodes(const CampusMap& map,
                                                const RouteResult& route) {
    std::string result;
    for (std::size_t i = 0; i < route.nodes.size(); ++i) {
        if (i != 0) {
            result += " -> ";
        }
        const Node* node = map.findNode(route.nodes[i]);
        result += node ? node->id : route.nodes[i];
    }
    return result;
}

} // namespace CuoGaoFeng
