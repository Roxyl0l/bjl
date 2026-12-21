#include "MapDisplay.h"
#include "Console.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <unordered_set>

namespace CuoGaoFeng {

bool MapDisplay::load(const std::string& mapPath, std::string& error) {
    originalLines_.clear();
    std::ifstream input(mapPath);
    if (!input) {
        error = "无法打开地图文件：" + mapPath;
        return false;
    }
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        originalLines_.push_back(line);
    }
    if (originalLines_.empty()) {
        error = "地图文件为空：" + mapPath;
        return false;
    }
    // 上传的 TXT 使用 UTF-8 BOM。BOM 不是地图字符，输出前去掉它，避免
    // 控制台在第一行开头显示一个多余的不可见字符。
    if (originalLines_.front().size() >= 3 &&
        static_cast<unsigned char>(originalLines_.front()[0]) == 0xEF &&
        static_cast<unsigned char>(originalLines_.front()[1]) == 0xBB &&
        static_cast<unsigned char>(originalLines_.front()[2]) == 0xBF) {
        originalLines_.front().erase(0, 3);
    }
    return true;
}

void MapDisplay::printFullMap() const {
    printLines(originalLines_);
}

void MapDisplay::printRouteMap(
    const CampusMap& map,
    const std::vector<std::vector<std::string>>& routes,
    const std::unordered_map<std::string, int>& congestionLevels) const {
    const OverlayResult result = overlay(map, routes, congestionLevels);
    printLines(result.lines, &result.roles);
}

void MapDisplay::printCongestionMap(
    const CampusMap& map,
    const std::unordered_map<std::string, int>& congestionLevels) const {
    auto result = overlay(map, std::vector<std::vector<std::string>>{},
                          congestionLevels);
    const auto level = [&](const std::string& id) {
        const auto found = congestionLevels.find(id);
        return found == congestionLevels.end() ? 0 : found->second;
    };
    std::unordered_set<std::string> entrances;
    for (const Place* p : map.allPlaces()) {
        entrances.insert(p->entryNodes.begin(), p->entryNodes.end());
    }
    // 只沿路网中的相邻节点着色。每段取两端较高等级，不继续向下一段传播。
    const auto priority = [](unsigned char role) {
        if (role == Console::Red) return 4;
        if (role == Console::Yellow) return 3;
        if (role == Console::Green) return 2;
        if (role == Console::Gray) return 1;
        return 0;
    };
    for (const Road* road : map.allRoads()) {
        const Node* a = map.findNode(road->from());
        const Node* b = map.findNode(road->to());
        if (!a || !b || (a->row != b->row && a->col != b->col)) continue;

        const int severity = std::max(level(a->id), level(b->id));
        const auto color = !road->isOpen() ? Console::Gray :
                           severity >= 2 ? Console::Red :
                           severity == 1 ? Console::Yellow : Console::Green;
        const int dr = (b->row > a->row) - (b->row < a->row);
        const int dc = (b->col > a->col) - (b->col < a->col);
        const int length = std::abs(b->row - a->row) + std::abs(b->col - a->col);
        for (int i = 0; i <= length; ++i) {
            // 门口在建筑边框上，保持原色。共用路口保留自身的人流标记。
            const bool endpoint = i == 0 || i == length;
            if (endpoint && entrances.count(i == 0 ? a->id : b->id)) continue;
            const int y = a->row - 1 + dr * i, x = a->col - 1 + dc * i;
            if (y < 0 || y >= static_cast<int>(result.lines.size()) ||
                x < 0 || x >= static_cast<int>(result.lines[y].size())) continue;
            char& ch = result.lines[y][x];
            if (!paintable(ch)) continue;
            auto& role = result.roles[y][x];
            if (endpoint && priority(role) > priority(color)) continue;
            role = color;
            if (!road->isOpen() && !endpoint && i == length / 2) ch = 'x';
        }
    }
    printLines(result.lines, &result.roles, true);
}

void MapDisplay::printLines(
    const std::vector<std::string>& lines,
    const std::vector<std::vector<unsigned char>>* roles,
    bool congestionMap) const {
    std::cout << '\n';
    std::cout << "-------------------- 校园完整地图 --------------------\n";
    for (std::size_t row = 0; row < lines.size(); ++row) {
        const std::string& line = lines[row];
        if (!roles || row >= roles->size()) {
            std::cout << line << '\n';
            continue;
        }
        // 连续同色字符一次输出，避免把中文说明拆成单个 UTF-8 字节。
        const auto& colors = (*roles)[row];
        for (std::size_t begin = 0; begin < line.size();) {
            std::size_t end = begin + 1;
            while (end < line.size() && colors[end] == colors[begin]) ++end;
            Console::writeColored(line.substr(begin, end - begin), colors[begin]);
            begin = end;
        }
        std::cout << '\n';
    }
    std::cout << "------------------------------------------------------\n";
    if (congestionMap) {
        Console::writeColored("红色 ! 拥挤", Console::Red);
        Console::writeColored("    黄色 ? 一般", Console::Yellow);
        Console::writeColored("    绿色 畅通", Console::Green);
        Console::writeColored("    灰色 x 关闭", Console::Gray);
        std::cout << '\n';
    } else {
        Console::writeColored("图例：", Console::Default);
        Console::writeColored("青色 时间最短", Console::Cyan);
        Console::writeColored("    绿色 道路长度最短", Console::Green);
        Console::writeColored("    紫色 最不拥挤", Console::Purple);
        Console::writeColored("    共用路段按路线颜色交替", Console::Default);
        std::cout << '\n';
        std::cout << "      > < ^ v 方向   红色 ! 拥挤   黄色 ? 一般   蓝色 S/E 起点/终点\n";
    }
}

bool MapDisplay::paintable(char value) {
    return value == '-' || value == '|' || value == '+' ||
           value == '/' || value == '\\' || value == '*' || value == '@';
}

MapDisplay::OverlayResult MapDisplay::overlay(
    const CampusMap& map, const std::vector<std::vector<std::string>>& routes,
    const std::unordered_map<std::string, int>& congestionLevels) const {
    OverlayResult result;
    result.lines = originalLines_;
    result.roles.resize(result.lines.size());
    std::vector<std::vector<unsigned char>> masks(result.lines.size());
    std::vector<std::vector<int>> firstSteps(result.lines.size());
    for (std::size_t row = 0; row < result.lines.size(); ++row) {
        result.roles[row].assign(result.lines[row].size(), 0);
        masks[row].assign(result.lines[row].size(), 0);
        firstSteps[row].assign(result.lines[row].size(), -1);
    }

    auto put = [&result](int row, int col, char marker, unsigned char role,
                         bool force) {
        if (row < 1 || row > static_cast<int>(result.lines.size())) {
            return;
        }
        std::string& line = result.lines[static_cast<std::size_t>(row - 1)];
        if (col < 1 || col > static_cast<int>(line.size())) {
            return;
        }
        char& target = line[static_cast<std::size_t>(col - 1)];
        if (force || paintable(target)) {
            target = marker;
            result.roles[static_cast<std::size_t>(row - 1)]
                        [static_cast<std::size_t>(col - 1)] = role;
        }
    };

    // 先标出拥挤路口，路线随后覆盖在道路上。
    for (const auto& pair : congestionLevels) {
        const Node* node = map.findNode(pair.first);
        if (!node || pair.second <= 0) {
            continue;
        }
        put(node->row, node->col, pair.second >= 2 ? '!' : '?',
            pair.second >= 2 ? 2 : 3, false);
    }

    struct ArrowCandidate {
        int row;
        int col;
        char arrow;
        std::size_t route;
    };
    std::vector<ArrowCandidate> arrows;

    for (std::size_t routeIndex = 0;
         routeIndex < routes.size() && routeIndex < 3; ++routeIndex) {
        const std::vector<std::string>& routeNodes = routes[routeIndex];
        const unsigned char routeBit =
            static_cast<unsigned char>(1u << routeIndex);
        int stepIndex = 0;
        for (std::size_t i = 1; i < routeNodes.size(); ++i) {
            const Node* first = map.findNode(routeNodes[i - 1]);
            const Node* second = map.findNode(routeNodes[i]);
            if (!first || !second) {
                continue;
            }
            int row = first->row;
            int col = first->col;
            const int rowStep = (second->row > row) - (second->row < row);
            const int colStep = (second->col > col) - (second->col < col);
            int lastPaintedRow = row;
            int lastPaintedCol = col;
            while (true) {
                const bool inside =
                    row >= 1 && row <= static_cast<int>(result.lines.size()) &&
                    col >= 1 &&
                    col <= static_cast<int>(
                               result.lines[static_cast<std::size_t>(row - 1)]
                                   .size());
                if (inside &&
                    paintable(result.lines[static_cast<std::size_t>(row - 1)]
                                            [static_cast<std::size_t>(col - 1)])) {
                    const std::size_t maskRow =
                        static_cast<std::size_t>(row - 1);
                    const std::size_t maskCol =
                        static_cast<std::size_t>(col - 1);
                    if (masks[maskRow][maskCol] == 0) {
                        firstSteps[maskRow][maskCol] = stepIndex;
                    }
                    masks[maskRow][maskCol] |= routeBit;
                    ++stepIndex;
                    lastPaintedRow = row;
                    lastPaintedCol = col;
                }
                if (row == second->row && col == second->col) {
                    break;
                }
                row += rowStep;
                col += colStep;
            }

            char arrow = '>';
            if (rowStep > 0) {
                arrow = 'v';
            } else if (rowStep < 0) {
                arrow = '^';
            } else if (colStep < 0) {
                arrow = '<';
            }
            int arrowRow = second->row - rowStep;
            int arrowCol = second->col - colStep;
            if (arrowRow < 1 || arrowCol < 1 ||
                arrowRow > static_cast<int>(result.lines.size()) ||
                arrowCol > static_cast<int>(
                               result.lines[static_cast<std::size_t>(arrowRow - 1)]
                                   .size()) ||
                !paintable(result.lines[static_cast<std::size_t>(arrowRow - 1)]
                                         [static_cast<std::size_t>(arrowCol - 1)])) {
                arrowRow = lastPaintedRow;
                arrowCol = lastPaintedCol;
            }
            if (arrowRow >= 1 && arrowCol >= 1 &&
                arrowRow <= static_cast<int>(result.lines.size()) &&
                arrowCol <= static_cast<int>(
                                result.lines[static_cast<std::size_t>(arrowRow - 1)]
                                    .size()) &&
                paintable(result.lines[static_cast<std::size_t>(arrowRow - 1)]
                                         [static_cast<std::size_t>(arrowCol - 1)])) {
                arrows.push_back({arrowRow, arrowCol, arrow, routeIndex});
            }
        }
    }

    auto routeRole = [](std::size_t index) -> unsigned char {
        if (index == 0) {
            return Console::Cyan;
        }
        if (index == 1) {
            return Console::Green;
        }
        if (index == 2) {
            return Console::Purple;
        }
        return Console::Gray;
    };

    for (std::size_t row = 0; row < masks.size(); ++row) {
        for (std::size_t col = 0; col < masks[row].size(); ++col) {
            const unsigned char mask = masks[row][col];
            if (mask == 0) {
                continue;
            }
            const bool single = (mask & (mask - 1)) == 0;
            if (!single) {
                std::size_t routeIndexes[3] = {0, 0, 0};
                std::size_t count = 0;
                for (std::size_t routeIndex = 0; routeIndex < 3;
                     ++routeIndex) {
                    if (mask & static_cast<unsigned char>(1u << routeIndex)) {
                        routeIndexes[count++] = routeIndex;
                    }
                }
                const int step = firstSteps[row][col];
                const std::size_t pick =
                    step < 0 ? 0
                             : static_cast<std::size_t>(step) % count;
                result.roles[row][col] = routeRole(routeIndexes[pick]);
                continue;
            }
            for (std::size_t routeIndex = 0; routeIndex < 3; ++routeIndex) {
                if (mask & static_cast<unsigned char>(1u << routeIndex)) {
                    result.roles[row][col] = routeRole(routeIndex);
                    break;
                }
            }
        }
    }

    for (const ArrowCandidate& arrow : arrows) {
        const std::size_t row = static_cast<std::size_t>(arrow.row - 1);
        const std::size_t col = static_cast<std::size_t>(arrow.col - 1);
        if (masks[row][col] !=
            static_cast<unsigned char>(1u << arrow.route)) {
            continue;
        }
        result.lines[row][col] = arrow.arrow;
        result.roles[row][col] = routeRole(arrow.route);
    }

    for (std::size_t routeIndex = 0;
         routeIndex < routes.size() && routeIndex < 3; ++routeIndex) {
        const std::vector<std::string>& routeNodes = routes[routeIndex];
        if (routeNodes.empty()) {
            continue;
        }
        const Node* start = map.findNode(routeNodes.front());
        const Node* end = map.findNode(routeNodes.back());
        if (start) {
            put(start->row, start->col, 'S', Console::Blue, true);
        }
        if (end) {
            put(end->row, end->col, 'E', Console::Blue, true);
        }
    }

    return result;
}

} // namespace CuoGaoFeng
