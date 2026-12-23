// MapDisplay.cpp
// MapDisplay 类的实现，核心是 overlay()：它复制一份原始地图，
// 在可绘制的道路字符上叠加拥堵标记、路线颜色、方向箭头和 S/E 标记。

#include "MapDisplay.h"
#include "Console.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <unordered_set>


// 读取地图文件：逐行读入 originalLines_，去掉行尾的 '\r'，
// 并去掉文件开头可能存在的 UTF-8 BOM。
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
    // 空地图没有显示意义，按错误处理。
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
    // 不传 roles，表示使用默认颜色原样输出。
    printLines(originalLines_);
}

void MapDisplay::printFullMapWithSidePanel(
    const std::vector<std::string>& sidePanelLines) const {
    // 公告栏从地图正文第一行的右侧开始显示。
    printLines(originalLines_, nullptr, false, &sidePanelLines, 0);
}

void MapDisplay::printRouteMap(
    const CampusMap& map,
    const std::vector<std::vector<std::string>>& routes,
    const std::unordered_map<std::string, int>& congestionLevels) const {
    // 先做叠加，再把叠加结果连同颜色信息一起打印。
    const OverlayResult result = overlay(map, routes, congestionLevels);
    printLines(result.lines, &result.roles);
}

void MapDisplay::printCongestionMap(
    const CampusMap& map,
    const std::unordered_map<std::string, int>& congestionLevels) const {
    // 拥堵图不画具体路线，只传空路线列表。
    auto result = overlay(map, std::vector<std::vector<std::string>>{},
                          congestionLevels);
    // level 是一个小工具：查不到拥堵等级时按 0 处理。
    const auto level = [&](const std::string& id) {
        const auto found = congestionLevels.find(id);
        return found == congestionLevels.end() ? 0 : found->second;
    };
    // 收集所有地点的入口节点，后面画路时要跳过这些门口位置。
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
    // 逐条道路给道路经过的字符染色：
    // 关闭的道路画灰色并在中间标记 'x'；否则按两端节点较高拥堵等级
    // 决定红/黄/绿。只处理水平或垂直的道路。
    for (const Road* road : map.allRoads()) {
        const Node* a = map.findNode(road->from());
        const Node* b = map.findNode(road->to());
        if (!a || !b || (a->row != b->row && a->col != b->col)) continue;

        // 取两端节点中较高的拥堵等级，等级 2 及以上画红色，1 画黄色，0 画绿色。
        const int severity = std::max(level(a->id), level(b->id));
        const auto color = !road->isOpen() ? Console::Gray :
                           severity >= 2 ? Console::Red :
                           severity == 1 ? Console::Yellow : Console::Green;
        // 计算从 a 到 b 每一步的行列方向（-1、0 或 1）以及总步数。
        const int dr = (b->row > a->row) - (b->row < a->row);
        const int dc = (b->col > a->col) - (b->col < a->col);
        const int length = std::abs(b->row - a->row) + std::abs(b->col - a->col);
        for (int i = 0; i <= length; ++i) {
            // 门口在建筑边框上，保持原色。共用路口保留自身的人流标记。
            const bool endpoint = i == 0 || i == length;
            if (endpoint && entrances.count(i == 0 ? a->id : b->id)) continue;
            // 地图数组下标从 0 开始，而节点行列号从 1 开始，所以要减 1。
            const int y = a->row - 1 + dr * i, x = a->col - 1 + dc * i;
            if (y < 0 || y >= static_cast<int>(result.lines.size()) ||
                x < 0 || x >= static_cast<int>(result.lines[y].size())) continue;
            // 只改写道路字符；建筑、文字等其他内容保持不动。
            char& ch = result.lines[y][x];
            if (!paintable(ch)) continue;
            auto& role = result.roles[y][x];
            if (endpoint && priority(role) > priority(color)) continue;
            // 给这个位置设置颜色；关闭道路的中点额外标记为 'x'。
            role = color;
            if (!road->isOpen() && !endpoint && i == length / 2) ch = 'x';
        }
    }
    printLines(result.lines, &result.roles, true);
}

void MapDisplay::writeColoredContent(
    const std::string& line,
    const std::vector<unsigned char>* colors) const {
    if (!colors || colors->size() < line.size()) {
        std::cout << line;
        return;
    }
    // 连续同色字符一次输出，避免把中文说明拆成单个 UTF-8 字节。
    for (std::size_t begin = 0; begin < line.size();) {
        std::size_t end = begin + 1;
        while (end < line.size() && (*colors)[end] == (*colors)[begin]) ++end;
        Console::writeColored(line.substr(begin, end - begin), (*colors)[begin]);
        begin = end;
    }
}

void MapDisplay::printLines(
    const std::vector<std::string>& lines,
    const std::vector<std::vector<unsigned char>>* roles,
    bool congestionMap,
    const std::vector<std::string>* sidePanelLines,
    std::size_t sidePanelStart) const {
    // 计算地图的显示宽度，用于画上下边框。这里按终端列数算，
    // 不是按字节数算，所以中文占 2 列。
    int mapWidth = 0;
    for (std::size_t row = 0; row < lines.size(); ++row) {
        mapWidth = std::max(mapWidth, Console::textWidth(lines[row]));
    }
    const std::string title = "校园完整地图";
    int dashCount = mapWidth - Console::textWidth(title) - 2;
    if (dashCount < 0) {
        dashCount = 0;
    }
    // 把标题居中：剩余位置平均分到左右两侧的短横线。
    const int leftDashes = dashCount / 2;
    const int rightDashes = dashCount - leftDashes;

    std::cout << '\n';
    std::cout << std::string(static_cast<std::size_t>(leftDashes), '-')
              << ' ' << title << ' '
              << std::string(static_cast<std::size_t>(rightDashes), '-')
              << '\n';
    // 逐行输出；有颜色信息时按颜色分段输出。
    for (std::size_t row = 0; row < lines.size(); ++row) {
        const std::string& line = lines[row];
        const std::vector<unsigned char>* colors = nullptr;
        if (roles && row < roles->size()) {
            colors = &(*roles)[row];
        }
        const bool hasSidePanel =
            sidePanelLines && row >= sidePanelStart &&
            row - sidePanelStart < sidePanelLines->size();
        if (!hasSidePanel) {
            writeColoredContent(line, colors);
            std::cout << '\n';
            continue;
        }
        // 地图这一行补齐到地图宽度，再在右侧输出公告栏该行。
        writeColoredContent(line, colors);
        const int padding = mapWidth - Console::textWidth(line);
        if (padding > 0) {
            std::cout << std::string(static_cast<std::size_t>(padding), ' ');
        }
        std::cout << "  " << (*sidePanelLines)[row - sidePanelStart] << '\n';
    }
    std::cout << std::string(static_cast<std::size_t>(mapWidth), '-') << '\n';
    if (congestionMap) {
        // 拥堵图专用图例。
        Console::writeColored("红色 ! 拥挤", Console::Red);
        Console::writeColored("    黄色 ? 一般", Console::Yellow);
        Console::writeColored("    绿色 畅通", Console::Green);
        Console::writeColored("    灰色 x 关闭", Console::Gray);
        std::cout << '\n';
    } else {
        // 路线图图例：三种路线颜色及公共路段的处理方式。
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
    // 这些字符表示地图上的道路，可以被路线/拥堵标记覆盖或染色。
    return value == '-' || value == '|' || value == '+' ||
           value == '/' || value == '\\' || value == '*' || value == '@';
}

MapDisplay::OverlayResult MapDisplay::overlay(
    const CampusMap& map, const std::vector<std::vector<std::string>>& routes,
    const std::unordered_map<std::string, int>& congestionLevels) const {
    // result.lines 保存最终文字，result.roles 保存每个字节的颜色。
    // masks 记录每个位置被哪些路线占用（按位记录），
    // firstSteps 记录第一次画到该位置时的步数，用于多路线交替颜色。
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

    // put：在指定行列放一个字符和颜色。row/col 从 1 开始；
    // force 为 true 时无条件覆盖，否则只覆盖可绘制的道路字符。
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
    // 先画拥堵标记：等级 2 及以上用 '!'，等级 1 用 '?'。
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

    // 最多处理 3 条路线，每条路线用一个二进制位（1、2、4）记录占用。
    // 一条路线由若干节点组成，节点之间用直线连接，逐格标记道路字符。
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
            // 计算本段路线的行进方向，并沿线一格一格地前进。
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
                    // 只有第一次被画到的位置才记录步数，供多路线交替颜色使用。
                    if (masks[maskRow][maskCol] == 0) {
                        firstSteps[maskRow][maskCol] = stepIndex;
                    }
                    // 用按位或记下“这条路线也经过这里”。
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

            // 根据行进方向选择箭头字符，箭头放在本段接近终点的位置。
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
            // 如果默认位置不是道路字符，就退回到本段最后画过的位置。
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

    // 路线颜色：第 1 条青色、第 2 条绿色、第 3 条紫色。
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

    // 根据 masks 给每个位置确定颜色：
    // 只有一条路线时用该路线颜色；多条路线共用时，用记录的步数对
    // 路线数量取余，让共用路段在几种颜色之间交替。
    for (std::size_t row = 0; row < masks.size(); ++row) {
        for (std::size_t col = 0; col < masks[row].size(); ++col) {
            const unsigned char mask = masks[row][col];
            if (mask == 0) {
                continue;
            }
            // 判断 mask 中是否只有一个二进制位被置位。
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

    // 最后把箭头写回地图：只有该位置仍只属于对应路线时才覆盖。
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

    // 标出每条路线的起点 S 和终点 E，强制覆盖原字符。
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

