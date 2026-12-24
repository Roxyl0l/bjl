// CampusMap.h
// 校园地图的路网数据：节点、地点、道路，以及它们之间的连接关系。
// CampusMap 负责从 CSV 加载路网、查询、增删改道路和保存道路数据。

#pragma once

#include "Road.h"

#include <string>
#include <unordered_map>
#include <vector>


// 路网中的一个节点（路口），row/col 是它在地图文本中的行号和列号。
// number 是供道路编号使用的路口号；0 表示该节点不是路口（建筑入口或直行节点）。
struct Node {
    std::string id;
    int row;
    int col;
    int number;
};

// 一个地点（如教学楼、食堂）：name 是显示名称，
// entryNodes 是可以进入该地点的节点，junctionNode 是统计人流用到的路口。
struct Place {
    std::string id;
    std::string name;
    std::vector<std::string> entryNodes;
    std::string junctionNode;
};

// 邻接表里的一项：从当前节点可以经 roadId 这条路走到 nodeId，路长 meters 米。
struct Neighbor {
    std::string nodeId;
    std::string roadId;
    int meters;
};

// 校园路网。
// 除了保存节点、地点、道路本身，还用 adjacency_ 保存“节点到相邻节点”的
// 连接信息，方便寻路和画图；*Order_ 记录加载顺序，保证输出顺序稳定。
// 道路使用“路口号-方向”编号；一条路两端都编号时，两个编号都指向同一个 Road。
class CampusMap {
public:
    // 从 dataDir 下的 nodes.txt、places.txt、roads.txt 加载路网。
    // 成功返回 true；失败返回 false 并把原因写入 error。
    bool load(const std::string& dataDir, std::string& error);

    // 按编号查找节点、地点或道路，找不到返回 nullptr。
    // 道路既可以用主编号查，也可以用同一道路另一端的编号查。
    const Node* findNode(const std::string& id) const;
    const Place* findPlace(const std::string& id) const;
    const Road* findRoad(const std::string& id) const;
    // 把道路主编号或对端编号转换成 roads.txt 中保存的主编号。
    std::string resolveRoadId(const std::string& typed) const;
    // 根据两端节点生成主编号；两端至少一端必须是带 number 的路口。
    std::string generateRoadId(const std::string& from,
                               const std::string& to,
                               std::string& error) const;

    // 返回 nodeId 的所有相邻节点及其道路；节点不存在时返回空列表。
    std::vector<Neighbor> neighbors(const std::string& nodeId) const;
    // 按加载顺序返回所有道路、地点、节点（元素为指向内部数据的只读指针）。
    std::vector<const Road*> allRoads() const;
    std::vector<const Place*> allPlaces() const;
    std::vector<const Node*> allNodes() const;

    // 把指定道路设为开放或关闭，道路不存在时返回 false。
    bool setRoadOpen(const std::string& roadId, bool open);
    // 新增、修改、删除道路，并同步维护邻接表；失败信息写入 error。
    // 道路相关操作的 roadId 可以是主编号，也可以是对端编号。
    bool addRoad(const Road& road, std::string& error);
    bool modifyRoad(const std::string& roadId, int meters,
                    const std::string& name, std::string& error);
    bool removeRoad(const std::string& roadId, std::string& error);
    // 把所有道路按 CSV 格式写入 path 文件。
    bool saveRoads(const std::string& path, std::string& error) const;

    // 把用户输入的地点编号或名称解析成标准的地点编号。
    std::string resolvePlaceId(const std::string& typed) const;

private:
    // 根据节点编号和道路两端生成别名索引，并校验主编号是否符合规则。
    bool rebuildRoadAliases(std::string& error);

    // 以下 map 用于按编号快速查找；Order 数组记录原始顺序。
    std::unordered_map<std::string, Node> nodes_;
    std::unordered_map<std::string, Place> places_;
    std::unordered_map<std::string, Road> roads_;
    std::unordered_map<std::string, std::vector<Neighbor>> adjacency_;
    std::vector<std::string> nodeOrder_;
    std::vector<std::string> placeOrder_;
    std::vector<std::string> roadOrder_;
    // 主编号及对端编号都映射到主编号；roadLabels_ 保存每条路的全部编号。
    std::unordered_map<std::string, std::string> roadIdLookup_;
    std::unordered_map<std::string, std::vector<std::string>> roadLabels_;
};
