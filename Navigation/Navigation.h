#pragma once

#include "../Map/CampusMap.h"
#include "../Traffic/Traffic.h"

#include <array>
#include <string>
#include <utility>
#include <vector>

// 路线计算模块：包含三种选路策略、路线结果结构和导航服务。

// 三种选路目标。
enum class RoutePreference {
    Fastest = 0,       // 按各路段状态的通行速度计算，总用时最短
    Shortest = 1,      // 道路总长度最短
    LeastCrowded = 2   // 拥挤避让代价最小
};

// 一条路线方案的完整结果。
struct RouteResult {
    bool reachable = false;             // 是否找到路线
    std::string error;                  // 找不到路线时的原因
    std::string fromPlace;             // 起点地点编号
    std::string toPlace;       // 终点地点编号
    std::string fromNode;             // 实际使用的起点入口节点
    std::string toNode;       // 实际使用的终点入口节点
    std::vector<std::string> nodes;     // 路线经过的节点序列
    std::vector<std::string> roads;     // 路线经过的道路编号序列
    int distance = 0;             // 道路总长度（米）
    int delay = 0;          // 路口拥挤避让代价总和（评分，不是秒数）
    long long timeTenths = 0; // 按路段状态通行速度计算的精确用时（0.1 秒）
    int timeSec = 0;          // 四舍五入后的预计步行时间（秒）
};

// 三种选路目标用同一个接口表示，具体计算由派生类完成。
class RouteStrategy {
public:
    virtual ~RouteStrategy() {}         // 虚析构函数，支持基类指针删除派生类对象
    virtual const char* name() const = 0; // 策略名称
    // 计算一条道路的代价：first 是主要代价，second 是次要比较标准。
    // roadTenths 是该道路按实时状态速度计算的用时（0.1 秒）。
    virtual std::pair<long long, long long> cost(
        int meters, int penalty, long long roadTenths) const = 0;
    // 比较两条路线在这套目标下哪条更好。
    virtual bool better(const RouteResult& candidate,
                        const RouteResult& current) const = 0;
};

// 时间最短策略。
class FastestRouteStrategy : public RouteStrategy {
public:
    const char* name() const;
    std::pair<long long, long long> cost(
        int meters, int penalty, long long roadTenths) const;
    bool better(const RouteResult& candidate,
                const RouteResult& current) const;
};

// 道路长度最短策略。
class ShortestRouteStrategy : public RouteStrategy {
public:
    const char* name() const;
    std::pair<long long, long long> cost(
        int meters, int penalty, long long roadTenths) const;
    bool better(const RouteResult& candidate,
                const RouteResult& current) const;
};

// 最不拥挤策略。
class LeastCrowdedRouteStrategy : public RouteStrategy {
public:
    const char* name() const;
    std::pair<long long, long long> cost(
        int meters, int penalty, long long roadTenths) const;
    bool better(const RouteResult& candidate,
                const RouteResult& current) const;
};

// 一次导航返回的全部方案：三条路线。
struct RouteAdvice {
    std::array<RoutePreference, 3> goals{
        RoutePreference::Fastest,
        RoutePreference::Shortest,
        RoutePreference::LeastCrowded};
    std::array<RouteResult, 3> routes;
};

// 导航服务：只在开放道路中搜索路线。
class NavigationService {
public:
    // 保存地图和人流服务的引用，计算时直接使用它们。
    NavigationService(const CampusMap& map, const TrafficService& traffic);

    // 计算三条互不相同的路线。
    RouteAdvice recommendRoutes(const std::string& fromPlace,
                                const std::string& toPlace,
                                const TrafficSnapshot& snapshot) const;

    // 按道路状态和长度计算用时（0.1 秒）：每米分别需要 8、10、20 个 0.1 秒。
    static long long travelTenthsFor(int meters, CongestionLevel level);
    // 路口拥挤对应的避让评分：畅通 0，一般 30，拥挤 100。
    static int penaltyFor(CongestionLevel level);
    // 返回选路目标的中文名称。
    static const char* preferenceName(RoutePreference pref);

private:
    const CampusMap& map_;           // 路网由地图模块提供
    const TrafficService& traffic_;  // 路口拥挤状态由人流模块提供
};
