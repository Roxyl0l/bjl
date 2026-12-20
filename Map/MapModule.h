#pragma once

#include "CampusMap.h"
#include "MapDisplay.h"

namespace CuoGaoFeng {

// 成员一维护路网和地图，其他模块从这里读取同一张图。
class MapModule {
public:
    bool load(const std::string& directory, std::string& error);
    const CampusMap& graph() const { return graph_; }
    const MapDisplay& display() const { return display_; }
    void manageRoads();

private:
    CampusMap graph_;
    MapDisplay display_;
    std::string roadsPath_;

    void changeRoad(const std::string& choice);
};

} // namespace CuoGaoFeng
