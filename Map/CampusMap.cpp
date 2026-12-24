// CampusMap.cpp
// CampusMap 类的实现：
// 1. 读取并校验 nodes.txt、places.txt、roads.txt；
// 2. 建立邻接表，支持查询和画图；
// 3. 提供道路的增删改查及保存功能。

#include "CampusMap.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <unordered_set>


// 去掉字符串首尾的空白字符（空格、制表符、换行等）。
static std::string trim(std::string value) {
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

// 按 delimiter 分割一行文本，并去掉每个字段首尾的空白。
// 如果行尾就是分隔符，会补一个空字段（例如 "a,b," 末尾的空字段）。
static std::vector<std::string> split(const std::string& line, char delimiter) {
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

// 把整段文本解析成整数；文本必须全部是合法数字（不能有多余字符）。
static bool parseInt(const std::string& text, int& value) {
    try {
        std::size_t consumed = 0;
        value = std::stoi(text, &consumed);
        return consumed == text.size();
    } catch (...) {
        return false;
    }
}

// 把文本解析成布尔值：1、true、TRUE、yes、是、open 都算 true。
static bool parseBool(const std::string& text) {
    return text == "1" || text == "true" || text == "TRUE" ||
           text == "yes" || text == "是" || text == "open";
}

// 只把英文字母转成小写，用于编号的不区分大小写比较。
static std::string lowerAscii(std::string value) {
    for (char& ch : value) {
        ch = static_cast<char>(
            std::tolower(static_cast<unsigned char>(ch)));
    }
    return value;
}


// 加载整个路网。
// 主要步骤：
// 1. 清空旧数据，分别读取节点、地点、道路三个 TXT 文件；
// 2. 根据道路建立双向邻接表；
// 3. 最后检查地点引用的节点是否都存在。
bool CampusMap::load(const std::string& dataDir, std::string& error) {
    nodes_.clear();
    places_.clear();
    roads_.clear();
    adjacency_.clear();
    nodeOrder_.clear();
    placeOrder_.clear();
    roadOrder_.clear();
    roadIdLookup_.clear();
    roadLabels_.clear();

    const std::string nodesPath = dataDir + "/nodes.txt";
    const std::string placesPath = dataDir + "/places.txt";
    const std::string roadsPath = dataDir + "/roads.txt";

    // 第一步：读取节点文件（id,row,col,number），忽略第一行表头。
    // number 为空或 0 表示该节点不是带编号的路口。
    std::ifstream nodesFile(nodesPath);
    if (!nodesFile) {
        error = "无法打开节点文件：" + nodesPath;
        return false;
    }
    std::string line;
    std::getline(nodesFile, line);
    std::unordered_set<int> junctionNumbers;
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
        int number = 0;
        if (fields.size() >= 4 && !fields[3].empty()) {
            if (!parseInt(fields[3], number) || number < 0) {
                error = "路口编号必须是非负整数：" + line;
                return false;
            }
        }
        if (number > 0 && !junctionNumbers.insert(number).second) {
            error = "路口编号重复：" + std::to_string(number);
            return false;
        }
        if (nodes_.find(fields[0]) != nodes_.end()) {
            error = "节点编号重复：" + fields[0];
            return false;
        }
        Node node{fields[0], row, col, number};
        nodeOrder_.push_back(node.id);
        nodes_.emplace(node.id, std::move(node));
    }

    // 第二步：读取地点文件（id,name,入口节点列表,junctionNode）。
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
        // 入口节点之间用 '|' 分隔，例如 "n1|n2"。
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

    // 第三步：读取道路文件（id,from,to,meters,open,name）。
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
        // 道路两端的节点必须已经在上面的节点文件中出现。
        Road road(fields[0], fields[1], fields[2], meters,
                  parseBool(fields[4]), fields[5]);
        if (!findNode(road.from()) || !findNode(road.to())) {
            error = "道路引用了不存在的节点：" + line;
            return false;
        }
        roadOrder_.push_back(road.id());
        roads_.emplace(road.id(), std::move(road));
    }

    // 道路编号来自“路口号-方向”，同一条路从两端看有两个合法编号。
    if (!rebuildRoadAliases(error)) {
        return false;
    }

    // 第四步：建立邻接表。每条路在两个方向各加一条记录。
    for (const std::string& roadId : roadOrder_) {
        const Road& road = roads_.at(roadId);
        adjacency_[road.from()].push_back({road.to(), road.id(), road.meters()});
        adjacency_[road.to()].push_back({road.from(), road.id(), road.meters()});
    }

    // 第五步：检查地点引用的统计路口和入口节点是否都存在于路网中。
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

// 按编号查节点，找不到返回 nullptr。
const Node* CampusMap::findNode(const std::string& id) const {
    const auto it = nodes_.find(id);
    return it == nodes_.end() ? nullptr : &it->second;
}

// 按编号或名称查地点；resolvePlaceId 会把名称/大小写不同的输入转成标准编号。
const Place* CampusMap::findPlace(const std::string& id) const {
    const auto it = places_.find(resolvePlaceId(id));
    return it == places_.end() ? nullptr : &it->second;
}

// 主编号和对端编号都指向同一条道路，内部仍只保存一个 Road 对象。
const Road* CampusMap::findRoad(const std::string& id) const {
    const auto alias = roadIdLookup_.find(id);
    if (alias == roadIdLookup_.end()) {
        return nullptr;
    }
    const auto it = roads_.find(alias->second);
    return it == roads_.end() ? nullptr : &it->second;
}

// 返回主编号本身；不是任何道路的合法编号时原样返回，方便调用方报错。
std::string CampusMap::resolveRoadId(const std::string& typed) const {
    const auto it = roadIdLookup_.find(typed);
    return it == roadIdLookup_.end() ? typed : it->second;
}

// 按“起点路口号-方向”生成编号，方向数字：1 上、2 下、3 左、4 右。
static std::string directionalRoadId(const Node& origin,
                                     const Node& target,
                                     std::string& error) {
    if (origin.number <= 0) {
        error = "起点节点没有路口编号";
        return "";
    }
    int direction = 0;
    if (target.col == origin.col && target.row < origin.row) {
        direction = 1;
    } else if (target.col == origin.col && target.row > origin.row) {
        direction = 2;
    } else if (target.row == origin.row && target.col < origin.col) {
        direction = 3;
    } else if (target.row == origin.row && target.col > origin.col) {
        direction = 4;
    } else {
        error = "道路必须沿水平或垂直方向连接两个不同位置的路口";
        return "";
    }
    return std::to_string(origin.number) + "-" + std::to_string(direction);
}

// 两端都编号时选路口号较小的一端作为主编号，另一端作为别名。
std::string CampusMap::generateRoadId(const std::string& from,
                                      const std::string& to,
                                      std::string& error) const {
    const Node* fromNode = findNode(from);
    const Node* toNode = findNode(to);
    if (!fromNode || !toNode) {
        error = "道路两端节点必须已经存在";
        return "";
    }
    if (fromNode == toNode) {
        error = "道路两端不能是同一个节点";
        return "";
    }
    if (fromNode->number <= 0 && toNode->number <= 0) {
        error = "道路两端都是未编号的入口节点，无法生成道路编号";
        return "";
    }
    const Node* origin = fromNode;
    const Node* target = toNode;
    if (fromNode->number <= 0) {
        origin = toNode;
        target = fromNode;
    } else if (toNode->number > 0 && toNode->number < fromNode->number) {
        origin = toNode;
        target = fromNode;
    }
    return directionalRoadId(*origin, *target, error);
}

// 加载道路后重建编号索引，并确认每条道路的主编号都由其两端自动生成。
bool CampusMap::rebuildRoadAliases(std::string& error) {
    roadIdLookup_.clear();
    roadLabels_.clear();
    for (const std::string& id : roadOrder_) {
        const Road& road = roads_.at(id);
        const std::string expected =
            generateRoadId(road.from(), road.to(), error);
        if (expected.empty()) {
            return false;
        }
        if (road.id() != expected) {
            error = "道路 " + road.id() + " 的编号不符合规则，应为 " + expected;
            return false;
        }
        std::vector<std::string> labels;
        labels.push_back(road.id());
        const Node* fromNode = findNode(road.from());
        const Node* toNode = findNode(road.to());
        if (fromNode->number > 0 && toNode->number > 0) {
            const Node* other = fromNode->number > toNode->number ? fromNode : toNode;
            const Node* origin = other == fromNode ? toNode : fromNode;
            const std::string alias = directionalRoadId(*other, *origin, error);
            if (alias.empty()) {
                return false;
            }
            labels.push_back(alias);
        }
        for (const std::string& label : labels) {
            if (roadIdLookup_.find(label) != roadIdLookup_.end()) {
                error = "道路编号重复：" + label;
                return false;
            }
            roadIdLookup_[label] = road.id();
        }
        roadLabels_[road.id()] = labels;
    }
    return true;
}

// 返回某节点的全部邻接项；节点不在邻接表中时返回空列表。
std::vector<Neighbor> CampusMap::neighbors(const std::string& nodeId) const {
    const auto it = adjacency_.find(nodeId);
    if (it == adjacency_.end()) {
        return {};
    }
    return it->second;
}

// 按 roadOrder_ 的顺序收集所有道路的只读指针。
std::vector<const Road*> CampusMap::allRoads() const {
    std::vector<const Road*> result;
    result.reserve(roadOrder_.size());
    for (const std::string& id : roadOrder_) {
        result.push_back(&roads_.at(id));
    }
    return result;
}

// 按 placeOrder_ 的顺序收集所有地点的只读指针。
std::vector<const Place*> CampusMap::allPlaces() const {
    std::vector<const Place*> result;
    result.reserve(placeOrder_.size());
    for (const std::string& id : placeOrder_) {
        result.push_back(&places_.at(id));
    }
    return result;
}

// 按 nodeOrder_ 的顺序收集所有节点的只读指针。
std::vector<const Node*> CampusMap::allNodes() const {
    std::vector<const Node*> result;
    result.reserve(nodeOrder_.size());
    for (const std::string& id : nodeOrder_) {
        result.push_back(&nodes_.at(id));
    }
    return result;
}

// 修改道路的开放状态，同时保留道路对象本身；传入任意一端编号都可以。
bool CampusMap::setRoadOpen(const std::string& roadId, bool open) {
    auto it = roads_.find(resolveRoadId(roadId));
    if (it == roads_.end()) {
        return false;
    }
    it->second.setOpen(open);
    return true;
}

// 新增道路：编号必须是根据两端节点生成的规范主编号，不能与已有主编号或别名重复。
// 成功后同时把这条道路加入两个方向的邻接表，并登记它的对端编号。
bool CampusMap::addRoad(const Road& road, std::string& error) {
    const std::string expected =
        generateRoadId(road.from(), road.to(), error);
    if (expected.empty()) {
        return false;
    }
    if (road.id() != expected) {
        error = "道路编号必须由两端节点自动生成，应为 " + expected;
        return false;
    }
    if (road.meters() <= 0) {
        error = "道路长度必须是正整数";
        return false;
    }
    const Node* fromNode = findNode(road.from());
    const Node* toNode = findNode(road.to());
    std::vector<std::string> labels;
    labels.push_back(expected);
    if (fromNode->number > 0 && toNode->number > 0) {
        const Node* other = fromNode->number > toNode->number ? fromNode : toNode;
        const Node* origin = other == fromNode ? toNode : fromNode;
        const std::string alias = directionalRoadId(*other, *origin, error);
        if (alias.empty()) {
            return false;
        }
        labels.push_back(alias);
    }
    for (const std::string& label : labels) {
        if (roadIdLookup_.find(label) != roadIdLookup_.end()) {
            error = "道路编号 " + label + " 已被现有道路使用";
            return false;
        }
    }
    roads_.emplace(road.id(), road);
    roadOrder_.push_back(road.id());
    adjacency_[road.from()].push_back({road.to(), road.id(), road.meters()});
    adjacency_[road.to()].push_back({road.from(), road.id(), road.meters()});
    for (const std::string& label : labels) {
        roadIdLookup_[label] = road.id();
    }
    roadLabels_[road.id()] = labels;
    return true;
}

// 修改道路的长度和名称。
// 长度变化后，要把邻接表中所有引用这条道路的记录一并更新。
bool CampusMap::modifyRoad(const std::string& roadId, int meters,
                           const std::string& name, std::string& error) {
    const std::string canonical = resolveRoadId(roadId);
    Road* road = nullptr;
    auto it = roads_.find(canonical);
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
    // 遍历每个节点的邻接表，更新道路长度。
    for (auto& pair : adjacency_) {
        for (Neighbor& neighbor : pair.second) {
            if (neighbor.roadId == canonical) {
                neighbor.meters = meters;
            }
        }
    }
    return true;
}

// 删除道路：从 roads_ 和 roadOrder_ 中移除，并清理邻接表中的相关记录。
bool CampusMap::removeRoad(const std::string& roadId, std::string& error) {
    const std::string canonical = resolveRoadId(roadId);
    if (roads_.find(canonical) == roads_.end()) {
        error = "道路不存在";
        return false;
    }
    const auto labelIt = roadLabels_.find(canonical);
    if (labelIt != roadLabels_.end()) {
        for (const std::string& label : labelIt->second) {
            roadIdLookup_.erase(label);
        }
        roadLabels_.erase(labelIt);
    }
    roads_.erase(canonical);
    roadOrder_.erase(
        std::remove(roadOrder_.begin(), roadOrder_.end(), canonical),
        roadOrder_.end());
    // 用 remove_if 把指向这条道路的邻接项移到末尾，再统一删除。
    for (auto& pair : adjacency_) {
        auto& neighbors = pair.second;
        neighbors.erase(
            std::remove_if(neighbors.begin(), neighbors.end(),
                           [&canonical](const Neighbor& neighbor) {
                               return neighbor.roadId == canonical;
                           }),
            neighbors.end());
    }
    return true;
}

// 把所有道路保存为 CSV，第一行是表头，顺序与 roadOrder_ 一致。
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

// 把用户输入解析成地点编号：
// 1. 如果输入本身就是编号，直接返回；
// 2. 否则忽略大小写比较编号，或者按中文名称匹配；
// 3. 都匹配不到就原样返回，后续查找会得到 nullptr。
std::string CampusMap::resolvePlaceId(const std::string& typed) const {
    if (places_.find(typed) != places_.end()) {
        return typed;
    }
    const std::string lower = lowerAscii(typed);
    for (const auto& pair : places_) {
        if (lowerAscii(pair.first) == lower || pair.second.name == typed) {
            return pair.first;
        }
    }
    return typed;
}
