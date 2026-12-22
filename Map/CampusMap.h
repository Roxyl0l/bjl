// CampusMap.h
// 校园地图的路网数据：节点、地点、道路，以及它们之间的连接关系。
// CampusMap 负责从 CSV 加载路网、查询、增删改道路和保存道路数据。

#pragma once

#include "Road.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace CuoGaoFeng {

// 路网中的一个节点（路口），row/col 是它在地图文本中的行号和列号。
struct Node {
    std::string id;
    int row;
    int col;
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
class CampusMap {
public:
    // 从 dataDirectory 下的 nodes.csv、places.csv、roads.csv 加载路网。
    // 成功返回 true；失败返回 false 并把原因写入 error。
    bool load(const std::string& dataDirectory, std::string& error);

    // 按编号查找节点、地点或道路，找不到返回 nullptr。
    const Node* findNode(const std::string& id) const;
    const Place* findPlace(const std::string& id) const;
    const Road* findRoad(const std::string& id) const;
    // 查找直接连接 first 和 second 两个节点的道路。
    const Road* findRoadBetween(const std::string& first,
                                const std::string& second) const;

    // 返回 nodeId 的所有相邻节点及其道路；节点不存在时返回空列表。
    std::vector<Neighbor> neighbors(const std::string& nodeId) const;
    // 按加载顺序返回所有道路、地点、节点（元素为指向内部数据的只读指针）。
    std::vector<const Road*> allRoads() const;
    std::vector<const Place*> allPlaces() const;
    std::vector<const Node*> allNodes() const;

    // 把指定道路设为开放或关闭，道路不存在时返回 false。
    bool setRoadOpen(const std::string& roadId, bool open);
    // 新增、修改、删除道路，并同步维护邻接表；失败信息写入 error。
    bool addRoad(const Road& road, std::string& error);
    bool modifyRoad(const std::string& roadId, int meters,
                    const std::string& name, std::string& error);
    bool removeRoad(const std::string& roadId, std::string& error);
    // 把所有道路按 CSV 格式写入 path 文件。
    bool saveRoads(const std::string& path, std::string& error) const;

    // 把用户输入的地点编号或名称解析成标准的地点编号。
    std::string resolvePlaceId(const std::string& typed) const;
    // 返回“编号（名称）”形式的地点描述，找不到时原样返回 id。
    std::string describePlace(const std::string& id) const;

private:
    // 以下 map 用于按编号快速查找；Order 数组记录原始顺序。
    std::unordered_map<std::string, Node> nodes_;
    std::unordered_map<std::string, Place> places_;
    std::unordered_map<std::string, Road> roads_;
    std::unordered_map<std::string, std::vector<Neighbor>> adjacency_;
    std::vector<std::string> nodeOrder_;
    std::vector<std::string> placeOrder_;
    std::vector<std::string> roadOrder_;
};

} // namespace CuoGaoFeng
