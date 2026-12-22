#include "Navigation.h"

#include <algorithm>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <utility>

// 路线搜索模块的实现。
// 核心思路：用 Dijkstra 算法在开放道路中寻找代价最低的路线。
namespace CuoGaoFeng {
namespace {

// 两个 long long 组成一条边/一条路线的代价。
// pair 的比较规则是先比较 first，再比较 second，因此可以实现“主要目标 + 次要目标”。
using ObjectiveCost = std::pair<long long, long long>;
using BannedRoads = std::unordered_set<std::string>;

// 优先队列中保存的状态：当前节点 + 到达该节点的累计代价。
struct QueueState {
    ObjectiveCost cost;
    std::string node;
};

// 优先队列的比较器，让代价小的节点排在前面（形成小顶堆）。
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

// 根据选路目标获取对应的策略对象。
// 返回基类引用，后面调用 cost()/better() 时会自动执行派生类的实现，
// 这就是多态的体现。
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

// 判断两条路线是否完全相同。
bool sameRoute(const RouteResult& left, const RouteResult& right) {
    return left.nodes == right.nodes && left.roads == right.roads;
}

// 判断候选路线是否已经出现在已选路线中。
bool isSelected(const RouteResult& candidate,
                const std::vector<RouteResult>& selected) {
    for (std::size_t i = 0; i < selected.size(); ++i) {
        if (sameRoute(candidate, selected[i])) {
            return true;
        }
    }
    return false;
}

// 核心寻路函数：使用 Dijkstra 算法搜索一条路线。
// map：路网；traffic：当前时间的人流快照；
// strategy：选路目标；bannedRoads：本次搜索禁止使用的道路。
RouteResult findRouteInternal(
    const CampusMap& map, const TrafficService& traffic,
    const std::string& startPlace, const std::string& destinationPlace,
    const TrafficSnapshot& snapshot, const RouteStrategy& strategy,
    const BannedRoads& bannedRoads) {
    RouteResult result;
    // 先检查起点和终点是否存在。
    const Place* start = map.findPlace(startPlace);
    const Place* destination = map.findPlace(destinationPlace);
    if (!start || !destination) {
        result.error = "起点或终点不存在，请使用地图中的地点编号";
        return result;
    }

    result.startPlace = start->id;
    result.destinationPlace = destination->id;

    // queue：待处理的节点，按累计代价从小到大取出。
    // best：记录每个节点当前已知的最小代价。
    // previous/previousRoad：记录每个节点是从哪个节点、哪条道路走过来的，
    // 用于最后倒推整条路线。
    std::priority_queue<QueueState, std::vector<QueueState>, QueueCompare> queue;
    std::unordered_map<std::string, ObjectiveCost> best;
    std::unordered_map<std::string, std::string> previous;
    std::unordered_map<std::string, std::string> previousRoad;
    std::unordered_set<std::string> targetEntries(destination->entryNodes.begin(),
                                                  destination->entryNodes.end());

    // 一个地点可能有多个入口，把起点的所有入口都作为初始节点，
    // 初始代价均为 0。
    const ObjectiveCost zero(0, 0);
    for (std::size_t i = 0; i < start->entryNodes.size(); ++i) {
        const std::string& entry = start->entryNodes[i];
        best[entry] = zero;
        queue.push(QueueState{zero, entry});
    }

    std::string reached;
    // Dijkstra 主循环：每次取出当前代价最小的节点。
    while (!queue.empty()) {
        const QueueState state = queue.top();
        queue.pop();
        // 如果这个节点已经以更小代价处理过，就跳过旧记录。
        const auto bestIt = best.find(state.node);
        if (bestIt == best.end() || state.cost != bestIt->second) {
            continue;
        }
        // 到达任意一个终点入口节点，就找到了最优路线。
        if (targetEntries.find(state.node) != targetEntries.end()) {
            reached = state.node;
            break;
        }

        // 遍历当前节点的所有相邻道路。
        const std::vector<Neighbor> neighbors = map.neighbors(state.node);
        for (std::size_t i = 0; i < neighbors.size(); ++i) {
            const Neighbor& neighbor = neighbors[i];
            // 计算不同备选路线时，会临时禁止部分道路。
            if (bannedRoads.find(neighbor.roadId) != bannedRoads.end()) {
                continue;
            }
            const Road* road = map.findRoad(neighbor.roadId);
            // 只走开放道路。
            if (!road || !road->isOpen()) {
                continue;
            }
            // 到达邻居节点时，根据该节点所在路口的拥挤等级计算代价。
            const int penalty = NavigationService::penaltyFor(
                traffic.levelAt(snapshot, neighbor.nodeId));
            // 不同策略会得到不同的道路代价。
            const ObjectiveCost edge = strategy.cost(neighbor.meters, penalty);
            const ObjectiveCost candidate(
                state.cost.first + edge.first,
                state.cost.second + edge.second);
            const auto old = best.find(neighbor.nodeId);
            // 如果新代价更小，就更新该节点的最优代价和前驱信息。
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

    // 从终点沿着 previous 倒推到起点，得到逆序的节点和道路。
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

    // 保存最终路线。
    result.reachable = true;
    result.startEntry = reversedNodes.front();
    result.destinationEntry = reversedNodes.back();
    result.nodes = reversedNodes;
    result.roads = reversedRoads;

    // 统计道路总长度。
    for (std::size_t i = 0; i < result.roads.size(); ++i) {
        const Road* road = map.findRoad(result.roads[i]);
        if (road) {
            result.distanceMeters += road->meters();
        }
    }
    // 统计所有经过路口的拥挤避让代价（起点不计，每到达一个节点计一次）。
    for (std::size_t i = 1; i < result.nodes.size(); ++i) {
        result.congestionPenalty += NavigationService::penaltyFor(
            traffic.levelAt(snapshot, result.nodes[i]));
    }
    // 预计用时 = 道路长度 / 1.25 + 路口拥挤延误。
    // 这里统一换算成 0.1 秒单位，避免使用小数。
    const long long timeTenths =
        static_cast<long long>(result.distanceMeters) * 8 +
        static_cast<long long>(result.congestionPenalty) * 10;
    result.travelTimeSeconds = static_cast<int>((timeTenths + 5) / 10);
    return result;
}

// 在候选路线中挑出当前策略下最好的一条，并排除已选路线。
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

// 搜索与已有路线不同的备选路线。
// 思路：轮流禁止已有路线中的某一段道路，再重新运行 Dijkstra。
// 如果两条不同路线存在，它们必然至少有一段道路不同，
// 因此通过禁止某段道路就能把它找出来。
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
        // 第二条路线：分别禁止第一条路线中的每一段道路。
        for (std::size_t i = 0; i < selected[0].roads.size(); ++i) {
            BannedRoads banned;
            banned.insert(selected[0].roads[i]);
            considerCandidate(
                findRouteInternal(map, traffic, startPlace, destinationPlace,
                                  snapshot, strategy, banned),
                selected, strategy, best);
        }
    } else {
        // 第三条路线：分别从第一条、第二条路线中各禁止一段道路。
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

// ===== 三种选路策略的实现 =====
const char* FastestRouteStrategy::name() const {
    return "时间最短";
}

std::pair<long long, long long> FastestRouteStrategy::cost(
    int meters, int penalty) const {
    // 步行速度按 1.25 米/秒估算：1 米 = 0.8 秒 = 8 个 0.1 秒单位。
    // first 是用时，second 是道路长度（用时相同时优先选更短的）。
    return std::pair<long long, long long>(
        static_cast<long long>(meters) * 8 +
            static_cast<long long>(penalty) * 10,
        meters);
}

bool FastestRouteStrategy::better(const RouteResult& candidate,
                                  const RouteResult& current) const {
    // 先比较预计用时，再比较拥挤代价，最后比较总长度。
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
    // first 是道路长度，second 是拥挤代价（长度相同时优先选不拥挤的）。
    return std::pair<long long, long long>(meters, penalty);
}

bool ShortestRouteStrategy::better(const RouteResult& candidate,
                                   const RouteResult& current) const {
    // 先比较总长度，再比较拥挤代价，最后比较用时。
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
    // first 是拥挤代价，second 是道路长度（拥挤程度相同时优先选更短的）。
    return std::pair<long long, long long>(penalty, meters);
}

bool LeastCrowdedRouteStrategy::better(const RouteResult& candidate,
                                       const RouteResult& current) const {
    // 先比较拥挤代价，再比较总长度，最后比较用时。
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

// 畅通、一般、拥挤对应的拥挤避让代价。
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
    // 通过基类接口调用派生类的 name()。
    return strategyFor(preference).name();
}

// 查询一条指定目标的路线；对外接口，内部调用 Dijkstra。
RouteResult NavigationService::findRoute(
    const std::string& startPlace, const std::string& destinationPlace,
    const TrafficSnapshot& snapshot, RoutePreference preference) const {
    return findRouteInternal(map_, traffic_, startPlace, destinationPlace,
                             snapshot, strategyFor(preference), BannedRoads());
}

// 计算三条不同路线并选出最终推荐方案。
RouteAdvice NavigationService::recommendRoutes(
    const std::string& startPlace, const std::string& destinationPlace,
    const TrafficSnapshot& snapshot) const {
    RouteAdvice advice;
    // 第一条：时间最短路线。
    advice.routes[0] = findRouteInternal(
        map_, traffic_, startPlace, destinationPlace, snapshot,
        strategyFor(advice.preferences[0]), BannedRoads());
    if (!advice.routes[0].reachable) {
        return advice;
    }

    // 后面两条路线要求与已有路线不同。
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

    // 从三条路线中挑出预计用时最短的一条作为最推荐方案。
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
