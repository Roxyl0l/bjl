// MapModule.h
// 地图模块入口：组合 CampusMap（路网）和 MapDisplay（显示），
// 并直接提供道路开放状态切换功能。

#pragma once

#include "CampusMap.h"
#include "MapDisplay.h"


// 成员一维护路网和地图，其他模块从这里读取同一张图。
class MapModule {
public:
    // 从 directory 加载路网数据和 map.txt，成功返回 true。
    bool load(const std::string& directory, std::string& error);
    // 供其他模块读取同一份路网和地图。
    const CampusMap& graph() const { return graph_; }
    const MapDisplay& display() const { return display_; }
    // 显示道路地图，并循环切换指定道路的开放/关闭状态。
    void manageRoads();

private:
    CampusMap graph_;
    MapDisplay display_;
    std::string roadsPath_;

};
