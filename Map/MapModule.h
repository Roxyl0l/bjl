// MapModule.h
// 地图模块入口：组合 CampusMap（路网）和 MapDisplay（显示），
// 并提供菜单式的道路管理功能。

#pragma once

#include "CampusMap.h"
#include "MapDisplay.h"

namespace CuoGaoFeng {

// 成员一维护路网和地图，其他模块从这里读取同一张图。
class MapModule {
public:
    // 从 directory 加载路网 CSV 和 map.txt，成功返回 true。
    bool load(const std::string& directory, std::string& error);
    // 供其他模块读取同一份路网和地图。
    const CampusMap& graph() const { return graph_; }
    const MapDisplay& display() const { return display_; }
    // 显示道路列表，并循环处理用户的增删改操作。
    void manageRoads();

private:
    CampusMap graph_;
    MapDisplay display_;
    std::string roadsPath_;

    // 根据用户选择的菜单项（1~4）执行对应的道路操作。
    void changeRoad(const std::string& choice);
};

} // namespace CuoGaoFeng
