#pragma once

#include "Road.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace CuoGaoFeng {

struct Node {
    std::string id;
    int row = 0;
    int col = 0;
};

struct Place {
    std::string id;
    std::string name;
    std::vector<std::string> entryNodes;
    std::string junctionNode;
};

struct Neighbor {
    std::string nodeId;
    std::string roadId;
    int meters = 0;
};

class CampusMap {
public:
    bool load(const std::string& dataDirectory, std::string& error);

    const Node* findNode(const std::string& id) const;
    const Place* findPlace(const std::string& id) const;
    const Road* findRoad(const std::string& id) const;
    const Road* findRoadBetween(const std::string& first,
                                const std::string& second) const;

    std::vector<Neighbor> neighbors(const std::string& nodeId) const;
    std::vector<const Road*> allRoads() const;
    std::vector<const Place*> allPlaces() const;
    std::vector<const Node*> allNodes() const;

    bool setRoadOpen(const std::string& roadId, bool open);
    bool addRoad(const Road& road, std::string& error);
    bool modifyRoad(const std::string& roadId, int meters,
                    const std::string& name, std::string& error);
    bool removeRoad(const std::string& roadId, std::string& error);
    bool saveRoads(const std::string& path, std::string& error) const;

    std::string resolvePlaceId(const std::string& typed) const;
    std::string describePlace(const std::string& id) const;

private:
    std::unordered_map<std::string, Node> nodes_;
    std::unordered_map<std::string, Place> places_;
    std::unordered_map<std::string, Road> roads_;
    std::unordered_map<std::string, std::vector<Neighbor>> adjacency_;
    std::vector<std::string> nodeOrder_;
    std::vector<std::string> placeOrder_;
    std::vector<std::string> roadOrder_;
};

} // namespace CuoGaoFeng
