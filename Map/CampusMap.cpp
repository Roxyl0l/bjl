#include "CampusMap.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <unordered_set>

namespace CuoGaoFeng {
namespace {

std::string trim(std::string value) {
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) {
        value.pop_back();
    }
    std::size_t start = 0;
    while (start < value.size() &&
           std::isspace(static_cast<unsigned char>(value[start]))) {
        ++start;
    }
    return value.substr(start);
}

std::vector<std::string> split(const std::string& line, char delimiter) {
    std::vector<std::string> fields;
    std::string field;
    std::stringstream stream(line);
    while (std::getline(stream, field, delimiter)) {
        fields.push_back(trim(field));
    }
    if (!line.empty() && line.back() == delimiter) {
        fields.emplace_back();
    }
    return fields;
}

bool parseInt(const std::string& text, int& value) {
    try {
        std::size_t consumed = 0;
        value = std::stoi(text, &consumed);
        return consumed == text.size();
    } catch (...) {
        return false;
    }
}

bool parseBool(const std::string& text) {
    return text == "1" || text == "true" || text == "TRUE" ||
           text == "yes" || text == "是" || text == "open";
}

std::string lowerAscii(std::string value) {
    for (char& character : value) {
        character = static_cast<char>(
            std::tolower(static_cast<unsigned char>(character)));
    }
    return value;
}

} // namespace

bool CampusMap::load(const std::string& dataDirectory, std::string& error) {
    nodes_.clear();
    places_.clear();
    roads_.clear();
    adjacency_.clear();
    nodeOrder_.clear();
    placeOrder_.clear();
    roadOrder_.clear();

    const std::string nodesPath = dataDirectory + "/nodes.csv";
    const std::string placesPath = dataDirectory + "/places.csv";
    const std::string roadsPath = dataDirectory + "/roads.csv";

    std::ifstream nodesFile(nodesPath);
    if (!nodesFile) {
        error = "无法打开节点文件：" + nodesPath;
        return false;
    }
    std::string line;
    std::getline(nodesFile, line);
    while (std::getline(nodesFile, line)) {
        if (trim(line).empty()) {
            continue;
        }
        const auto fields = split(line, ',');
        if (fields.size() < 3) {
            error = "节点文件格式错误：" + line;
            return false;
        }
        int row = 0;
        int col = 0;
        if (!parseInt(fields[1], row) || !parseInt(fields[2], col)) {
            error = "节点坐标不是整数：" + line;
            return false;
        }
        Node node{fields[0], row, col};
        nodeOrder_.push_back(node.id);
        nodes_.emplace(node.id, std::move(node));
    }

    std::ifstream placesFile(placesPath);
    if (!placesFile) {
        error = "无法打开地点文件：" + placesPath;
        return false;
    }
    std::getline(placesFile, line);
    while (std::getline(placesFile, line)) {
        if (trim(line).empty()) {
            continue;
        }
        const auto fields = split(line, ',');
        if (fields.size() < 4) {
            error = "地点文件格式错误：" + line;
            return false;
        }
        Place place;
        place.id = fields[0];
        place.name = fields[1];
        place.junctionNode = fields[3];
        std::stringstream entries(fields[2]);
        std::string entry;
        while (std::getline(entries, entry, '|')) {
            if (!entry.empty()) {
                place.entryNodes.push_back(entry);
            }
        }
        if (place.entryNodes.empty()) {
            error = "地点没有入口节点：" + place.id;
            return false;
        }
        placeOrder_.push_back(place.id);
        places_.emplace(place.id, std::move(place));
    }

    std::ifstream roadsFile(roadsPath);
    if (!roadsFile) {
        error = "无法打开道路文件：" + roadsPath;
        return false;
    }
    std::getline(roadsFile, line);
    while (std::getline(roadsFile, line)) {
        if (trim(line).empty()) {
            continue;
        }
        const auto fields = split(line, ',');
        if (fields.size() < 6) {
            error = "道路文件格式错误：" + line;
            return false;
        }
        int meters = 0;
        if (!parseInt(fields[3], meters) || meters <= 0) {
            error = "道路长度必须是正整数：" + line;
            return false;
        }
        Road road(fields[0], fields[1], fields[2], meters,
                  parseBool(fields[4]), fields[5]);
        if (!findNode(road.from()) || !findNode(road.to())) {
            error = "道路引用了不存在的节点：" + line;
            return false;
        }
        roadOrder_.push_back(road.id());
        roads_.emplace(road.id(), std::move(road));
    }

    for (const std::string& roadId : roadOrder_) {
        const Road& road = roads_.at(roadId);
        adjacency_[road.from()].push_back({road.to(), road.id(), road.meters()});
        adjacency_[road.to()].push_back({road.from(), road.id(), road.meters()});
    }

    for (const auto& pair : places_) {
        const Place& place = pair.second;
        if (!findNode(place.junctionNode)) {
            error = "地点引用了不存在的统计路口：" + place.id;
            return false;
        }
        for (const std::string& entry : place.entryNodes) {
            if (!findNode(entry)) {
                error = "地点引用了不存在的入口节点：" + place.id;
                return false;
            }
        }
    }

    return true;
}

const Node* CampusMap::findNode(const std::string& id) const {
    const auto it = nodes_.find(id);
    return it == nodes_.end() ? nullptr : &it->second;
}

const Place* CampusMap::findPlace(const std::string& id) const {
    const auto it = places_.find(resolvePlaceId(id));
    return it == places_.end() ? nullptr : &it->second;
}

const Road* CampusMap::findRoad(const std::string& id) const {
    const auto it = roads_.find(id);
    return it == roads_.end() ? nullptr : &it->second;
}

const Road* CampusMap::findRoadBetween(const std::string& first,
                                       const std::string& second) const {
    const auto neighborsIt = adjacency_.find(first);
    if (neighborsIt != adjacency_.end()) {
        for (const Neighbor& neighbor : neighborsIt->second) {
            if (neighbor.nodeId == second) {
                return findRoad(neighbor.roadId);
            }
        }
    }
    return nullptr;
}

std::vector<Neighbor> CampusMap::neighbors(const std::string& nodeId) const {
    const auto it = adjacency_.find(nodeId);
    if (it == adjacency_.end()) {
        return {};
    }
    return it->second;
}

std::vector<const Road*> CampusMap::allRoads() const {
    std::vector<const Road*> result;
    result.reserve(roadOrder_.size());
    for (const std::string& id : roadOrder_) {
        result.push_back(&roads_.at(id));
    }
    return result;
}

std::vector<const Place*> CampusMap::allPlaces() const {
    std::vector<const Place*> result;
    result.reserve(placeOrder_.size());
    for (const std::string& id : placeOrder_) {
        result.push_back(&places_.at(id));
    }
    return result;
}

std::vector<const Node*> CampusMap::allNodes() const {
    std::vector<const Node*> result;
    result.reserve(nodeOrder_.size());
    for (const std::string& id : nodeOrder_) {
        result.push_back(&nodes_.at(id));
    }
    return result;
}

bool CampusMap::setRoadOpen(const std::string& roadId, bool open) {
    auto it = roads_.find(roadId);
    if (it == roads_.end()) {
        return false;
    }
    it->second.setOpen(open);
    return true;
}

bool CampusMap::addRoad(const Road& road, std::string& error) {
    if (road.id().empty() || findRoad(road.id())) {
        error = "道路编号为空或已经存在";
        return false;
    }
    if (!findNode(road.from()) || !findNode(road.to())) {
        error = "道路两端节点必须已经存在";
        return false;
    }
    if (road.meters() <= 0) {
        error = "道路长度必须是正整数";
        return false;
    }
    roads_.emplace(road.id(), road);
    roadOrder_.push_back(road.id());
    adjacency_[road.from()].push_back({road.to(), road.id(), road.meters()});
    adjacency_[road.to()].push_back({road.from(), road.id(), road.meters()});
    return true;
}

bool CampusMap::modifyRoad(const std::string& roadId, int meters,
                           const std::string& name, std::string& error) {
    Road* road = nullptr;
    auto it = roads_.find(roadId);
    if (it != roads_.end()) {
        road = &it->second;
    }
    if (!road) {
        error = "道路不存在";
        return false;
    }
    if (meters <= 0 || name.empty()) {
        error = "道路长度必须为正整数，名称不能为空";
        return false;
    }
    road->setMeters(meters);
    road->setName(name);
    for (auto& pair : adjacency_) {
        for (Neighbor& neighbor : pair.second) {
            if (neighbor.roadId == roadId) {
                neighbor.meters = meters;
            }
        }
    }
    return true;
}

bool CampusMap::removeRoad(const std::string& roadId, std::string& error) {
    if (roads_.find(roadId) == roads_.end()) {
        error = "道路不存在";
        return false;
    }
    roads_.erase(roadId);
    roadOrder_.erase(
        std::remove(roadOrder_.begin(), roadOrder_.end(), roadId),
        roadOrder_.end());
    for (auto& pair : adjacency_) {
        auto& neighbors = pair.second;
        neighbors.erase(
            std::remove_if(neighbors.begin(), neighbors.end(),
                           [&roadId](const Neighbor& neighbor) {
                               return neighbor.roadId == roadId;
                           }),
            neighbors.end());
    }
    return true;
}

bool CampusMap::saveRoads(const std::string& path, std::string& error) const {
    std::ofstream output(path);
    if (!output) {
        error = "无法写入道路文件：" + path;
        return false;
    }
    output << "id,from,to,meters,open,name\n";
    for (const std::string& id : roadOrder_) {
        const Road& road = roads_.at(id);
        output << road.id() << ',' << road.from() << ',' << road.to() << ','
               << road.meters() << ',' << (road.isOpen() ? 1 : 0) << ','
               << road.name() << '\n';
    }
    return true;
}

std::string CampusMap::resolvePlaceId(const std::string& typed) const {
    if (places_.find(typed) != places_.end()) {
        return typed;
    }
    const std::string lowered = lowerAscii(typed);
    for (const auto& pair : places_) {
        if (lowerAscii(pair.first) == lowered || pair.second.name == typed) {
            return pair.first;
        }
    }
    return typed;
}

std::string CampusMap::describePlace(const std::string& id) const {
    const Place* place = findPlace(id);
    if (!place) {
        return id;
    }
    return place->id + "（" + place->name + "）";
}

} // namespace CuoGaoFeng
