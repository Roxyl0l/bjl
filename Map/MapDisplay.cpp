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

namespace {
// 路线图例放在地图右侧索引区的空白处，与“建筑索引”“道路图例”左对齐。
// row 是该文字所在的地图行下标（从 0 开始），不会增加地图行数。
struct RouteLegendItem {
    std::size_t row;
    const char* text;
    unsigned char color;
};

const RouteLegendItem kRouteLegend[] = {
    {39, "路线图例", Console::Default},
    {40, "---------------------", Console::Default},
    {41, "青色 时间最短", Console::Cyan},
    {42, "绿色 道路长度最短", Console::Green},
    {43, "紫色 最不拥挤", Console::Purple},
    {44, "共用路段按路线颜色交替", Console::Default},
    {45, "> < ^ v 方向", Console::Default},
    {46, "红色 ! 拥挤   黄色 ? 一般", Console::Default},
    {47, "蓝色 S/E 起点/终点", Console::Default}
};

const std::size_t kRouteLegendColumn = 73;
const std::size_t kMaxRoutes = 3;

// 给一组地图行补上右侧路线图例；roles 用于保留各项的显示颜色。
void appendRouteLegend(std::vector<std::string>& lines,
                       std::vector<std::vector<unsigned char>>* roles) {
    for (const RouteLegendItem& item : kRouteLegend) {
        if (item.row >= lines.size()) continue;
        std::string& line = lines[item.row];
        const int width = Console::textWidth(line);
        if (width > static_cast<int>(kRouteLegendColumn)) continue;
        line.append(kRouteLegendColumn - static_cast<std::size_t>(width), ' ');
        const std::size_t begin = line.size();
        line += item.text;
        if (roles) {
            std::vector<unsigned char>& rowRoles = (*roles)[item.row];
            rowRoles.resize(line.size(), Console::Default);
            for (std::size_t i = begin; i < line.size(); ++i) {
                rowRoles[i] = item.color;
            }
        }
    }
}

std::vector<std::vector<unsigned char>> defaultRoles(
    const std::vector<std::string>& lines) {
    std::vector<std::vector<unsigned char>> roles(lines.size());
    for (std::size_t row = 0; row < lines.size(); ++row) {
        roles[row].assign(lines[row].size(), Console::Default);
    }
    return roles;
}
}  // namespace


// 读取地图文件：逐行读入 mapLines_，去掉行尾的 '\r'，
// 并去掉文件开头可能存在的 UTF-8 BOM。
bool MapDisplay::load(const std::string& mapPath, std::string& error) {
    mapLines_.clear();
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
        mapLines_.push_back(line);
    }
    // 空地图没有显示意义，按错误处理。
    if (mapLines_.empty()) {
        error = "地图文件为空：" + mapPath;
        return false;
    }
    // 上传的 TXT 使用 UTF-8 BOM。BOM 不是地图字符，输出前去掉它，避免
    // 控制台在第一行开头显示一个多余的不可见字符。
    if (mapLines_.front().size() >= 3 &&
        static_cast<unsigned char>(mapLines_.front()[0]) == 0xEF &&
        static_cast<unsigned char>(mapLines_.front()[1]) == 0xBB &&
        static_cast<unsigned char>(mapLines_.front()[2]) == 0xBF) {
        mapLines_.front().erase(0, 3);
    }
    return true;
}

void MapDisplay::printFullMap() const {
    // 地图本身不改色，右侧的路线图例使用各自的提示色。
    std::vector<std::string> lines = mapLines_;
    std::vector<std::vector<unsigned char>> roles = defaultRoles(lines);
    appendRouteLegend(lines, &roles);
    printLines(lines, &roles);
}

void MapDisplay::printFullMapWithSidePanel(
    const std::vector<std::string>& panelLines) const {
    // 公告栏从地图正文第一行的右侧开始显示。
    std::vector<std::string> lines = mapLines_;
    std::vector<std::vector<unsigned char>> roles = defaultRoles(lines);
    appendRouteLegend(lines, &roles);
    printLines(lines, &roles, false, &panelLines, 0);
}

void MapDisplay::printRouteMap(
    const CampusMap& map,
    const std::vector<std::vector<std::string>>& routes,
    const std::unordered_map<std::string, int>& levelMap) const {
    // 先做叠加，再把叠加结果连同颜色信息一起打印。
    OverlayResult result = overlay(map, routes, levelMap);
    appendRouteLegend(result.lines, &result.roles);
    printLines(result.lines, &result.roles);
}

void MapDisplay::printCongestionMap(
    const CampusMap& map,
    const std::unordered_map<std::string, int>& levelMap) const {
    // 拥堵图不画具体路线，只传空路线列表。
    auto result = overlay(map, std::vector<std::vector<std::string>>{},
                          levelMap);
    // level 是一个小工具：查不到拥堵等级时按 0 处理。
    const auto level = [&](const std::string& id) {
        const auto found = levelMap.find(id);
        return found == levelMap.end() ? 0 : found->second;
    };
    // 收集所有地点的入口节点，后面画路时要跳过这些门口位置。
    std::unordered_set<std::string> entrances;
    for (const Place* p : map.allPlaces()) {
        entrances.insert(p->entryNodes.begin(), p->entryNodes.end());
    }
    // 只沿路网中的相邻节点着色。每段取两端较高等级，不继续向下一段传播。
    const auto rank = [](unsigned char role) {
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
        const int maxLevel = std::max(level(a->id), level(b->id));
        const auto color = !road->isOpen() ? Console::Gray :
                           maxLevel >= 2 ? Console::Red :
                           maxLevel == 1 ? Console::Yellow : Console::Green;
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
            if (endpoint && rank(role) > rank(color)) continue;
            // 给这个位置设置颜色；关闭道路的中点额外标记为 'x'。
            role = color;
            if (!road->isOpen() && !endpoint && i == length / 2) ch = 'x';
        }
    }
    printLines(result.lines, &result.roles, true);
}

void MapDisplay::printRoadManagementMap(const CampusMap& map) const {
    // 管理端地图直接在原地图上着色和写编号，不插入字符、不移动原有列：
    // 一位数只覆盖原来的 '+'；两位数占用 '+' 和左或右相邻的一格。
    // 路口位于行尾时，第二位数字追加到行尾空位，地图总宽度保持不变。
    std::vector<std::string> lines = mapLines_;
    std::vector<std::vector<unsigned char>> roles = defaultRoles(lines);

    // 先决定每个两位数编号向哪边展开。优先借用空格；两侧都是道路
    // 字符时向较长的一侧展开，让较短的路段仍留有可见的彩色字符。
    // -1 表示占用左边的相邻格，1 表示占用右边的相邻格。
    std::unordered_map<int, int> labelDirection;
    for (const Node* node : map.allNodes()) {
        if (!node || node->number < 10) continue;
        const int row = node->row - 1;
        const int col = node->col - 1;
        if (row < 0 || row >= static_cast<int>(lines.size()) ||
            col < 0 || col >= static_cast<int>(lines[row].size())) {
            continue;
        }
        const std::string& line = lines[row];
        const char left = col > 0 ? line[col - 1] : ' ';
        // 行尾省略的空格也视为留白；右侧展宽只追加在行尾，不会移动已有字符。
        const char right = col + 1 < static_cast<int>(line.size())
                               ? line[col + 1] : ' ';
        const bool leftFree = left == ' ';
        const bool rightFree = right == ' ';
        int direction = 1;
        if (!rightFree && col > 0) {
            if (leftFree) {
                direction = -1;
            } else {
                int leftRun = 0;
                for (int x = col - 1; x >= 0 && line[x] == '-'; --x) {
                    ++leftRun;
                }
                int rightRun = 0;
                for (int x = col + 1;
                     x < static_cast<int>(line.size()) && line[x] == '-'; ++x) {
                    ++rightRun;
                }
                direction = leftRun > rightRun ? -1 : 1;
            }
        }
        labelDirection[node->number] = direction;
    }

    // 建筑物入口的端点保持原样；其余道路字符按照道路是否开放着色。
    std::unordered_set<std::string> entrances;
    for (const Place* place : map.allPlaces()) {
        entrances.insert(place->entryNodes.begin(), place->entryNodes.end());
    }
    for (const Road* road : map.allRoads()) {
        const Node* a = map.findNode(road->from());
        const Node* b = map.findNode(road->to());
        if (!a || !b || (a->row != b->row && a->col != b->col)) continue;
        const unsigned char color =
            road->isOpen() ? Console::Green : Console::Red;
        const int dr = (b->row > a->row) - (b->row < a->row);
        const int dc = (b->col > a->col) - (b->col < a->col);
        const int length =
            std::abs(b->row - a->row) + std::abs(b->col - a->col);
        for (int i = 0; i <= length; ++i) {
            const bool endpoint = i == 0 || i == length;
            const Node* at = i == 0 ? a : b;
            if (endpoint && entrances.count(at->id)) continue;
            // 编号路口本身稍后会被黄色编号覆盖，这里跳过它的 '+'。
            if (endpoint && at->number > 0) continue;
            const int y = a->row - 1 + dr * i;
            const int x = a->col - 1 + dc * i;
            if (y < 0 || y >= static_cast<int>(lines.size()) ||
                x < 0 || x >= static_cast<int>(lines[y].size())) {
                continue;
            }
            if (!paintable(lines[y][x])) continue;
            // 多个入口端点共用的位置，只要有一条相邻道路关闭就显示红色。
            if (endpoint && roles[y][x] == Console::Red) continue;
            roles[y][x] = color;
        }
    }

    // 用黄色编号覆盖对应路口；两位数的另一格可能借用了道路字符。
    for (const Node* node : map.allNodes()) {
        if (!node || node->number <= 0) continue;
        const int row = node->row - 1;
        const int col = node->col - 1;
        if (row < 0 || row >= static_cast<int>(lines.size()) ||
            col < 0 || col >= static_cast<int>(lines[row].size())) {
            continue;
        }
        const std::string label = std::to_string(node->number);
        int start = col;
        if (label.size() > 1) {
            const auto found = labelDirection.find(node->number);
            if (found != labelDirection.end() && found->second < 0) {
                start = col - 1;
            }
        }
        if (start < 0) start = col;
        const std::size_t width =
            static_cast<std::size_t>(start) + label.size();
        if (lines[row].size() < width) {
            lines[row].resize(width, ' ');
            roles[row].resize(width, Console::Default);
        }
        for (std::size_t i = 0; i < label.size(); ++i) {
            lines[row][static_cast<std::size_t>(start) + i] = label[i];
            roles[row][static_cast<std::size_t>(start) + i] = Console::Yellow;
        }
    }

    printLines(lines, &roles);

    // 两个编号路口上下或左右紧邻时，两个 '+' 都变成了编号，
    // 中间没有可染色的路面字符。下面用文字补充这些路段的状态。
    std::cout << "相邻路口直连路段：\n";
    for (const Road* road : map.allRoads()) {
        const Node* a = map.findNode(road->from());
        const Node* b = map.findNode(road->to());
        if (!a || !b || a->number <= 0 || b->number <= 0) continue;
        if (std::abs(a->row - b->row) + std::abs(a->col - b->col) != 1) {
            continue;
        }
        const unsigned char color =
            road->isOpen() ? Console::Green : Console::Red;
        const std::string text =
            "  " + std::to_string(a->number) + " <-> " +
            std::to_string(b->number) + "（" + road->id() + " " +
            road->name() + "）：" + (road->isOpen() ? "开放" : "关闭");
        Console::writeColored(text, color);
        std::cout << '\n';
    }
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
    bool showLegend,
    const std::vector<std::string>* panelLines,
    std::size_t panelStart) const {
    // 计算地图的显示宽度，用于画上下边框。这里按终端列数算，
    // 不是按字节数算，所以中文占 2 列。
    int mapWidth = 0;
    for (std::size_t row = 0; row < lines.size(); ++row) {
        mapWidth = std::max(mapWidth, Console::textWidth(lines[row]));
    }
    const std::string title = "校园完整地图";
    int dash = mapWidth - Console::textWidth(title) - 2;
    if (dash < 0) {
        dash = 0;
    }
    // 把标题居中：剩余位置平均分到左右两侧的短横线。
    const int leftDash = dash / 2;
    const int rightDash = dash - leftDash;

    std::cout << '\n';
    std::cout << std::string(static_cast<std::size_t>(leftDash), '-')
              << ' ' << title << ' '
              << std::string(static_cast<std::size_t>(rightDash), '-')
              << '\n';
    // 逐行输出；有颜色信息时按颜色分段输出。
    for (std::size_t row = 0; row < lines.size(); ++row) {
        const std::string& line = lines[row];
        const std::vector<unsigned char>* colors = nullptr;
        if (roles && row < roles->size()) {
            colors = &(*roles)[row];
        }
        const bool hasPanel =
            panelLines && row >= panelStart &&
            row - panelStart < panelLines->size();
        if (!hasPanel) {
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
        std::cout << "  " << (*panelLines)[row - panelStart] << '\n';
    }
    std::cout << std::string(static_cast<std::size_t>(mapWidth), '-') << '\n';
    if (showLegend) {
        // 拥堵图专用图例。
        Console::writeColored("红色 ! 拥挤", Console::Red);
        Console::writeColored("    黄色 ? 一般", Console::Yellow);
        Console::writeColored("    绿色 畅通", Console::Green);
        Console::writeColored("    灰色 x 关闭", Console::Gray);
        std::cout << '\n';
        std::cout << "道路速度：畅通 1.25 米/秒  一般 1.00 米/秒  拥挤 0.50 米/秒\n";
    }
}

bool MapDisplay::paintable(char value) {
    // 这些字符表示地图上的道路，可以被路线/拥堵标记覆盖或染色。
    return value == '-' || value == '|' || value == '+' ||
           value == '/' || value == '\\' || value == '*' || value == '@';
}

MapDisplay::OverlayResult MapDisplay::overlay(
    const CampusMap& map, const std::vector<std::vector<std::string>>& routes,
    const std::unordered_map<std::string, int>& levelMap) const {
    // result.lines 保存最终文字，result.roles 保存每个字节的颜色。
    // masks 记录每个位置被哪些路线占用（按位记录），
    // steps 记录第一次画到该位置时的步数，用于多路线交替颜色。
    OverlayResult result;
    result.lines = mapLines_;
    result.roles.resize(result.lines.size());
    std::vector<std::vector<unsigned char>> masks(result.lines.size());
    std::vector<std::vector<int>> steps(result.lines.size());
    for (std::size_t row = 0; row < result.lines.size(); ++row) {
        result.roles[row].assign(result.lines[row].size(), 0);
        masks[row].assign(result.lines[row].size(), 0);
        steps[row].assign(result.lines[row].size(), -1);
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
    for (const auto& pair : levelMap) {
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
    for (std::size_t idx = 0;
         idx < routes.size() && idx < kMaxRoutes; ++idx) {
        const std::vector<std::string>& nodes = routes[idx];
        const unsigned char bit =
            static_cast<unsigned char>(1u << idx);
        int step = 0;
        for (std::size_t i = 1; i < nodes.size(); ++i) {
            const Node* first = map.findNode(nodes[i - 1]);
            const Node* second = map.findNode(nodes[i]);
            if (!first || !second) {
                continue;
            }
            int row = first->row;
            int col = first->col;
            // 计算本段路线的行进方向，并沿线一格一格地前进。
            const int dr = (second->row > row) - (second->row < row);
            const int dc = (second->col > col) - (second->col < col);
            int lastRow = row;
            int lastCol = col;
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
                    const std::size_t mr =
                        static_cast<std::size_t>(row - 1);
                    const std::size_t mc =
                        static_cast<std::size_t>(col - 1);
                    // 只有第一次被画到的位置才记录步数，供多路线交替颜色使用。
                    if (masks[mr][mc] == 0) {
                        steps[mr][mc] = step;
                    }
                    // 用按位或记下“这条路线也经过这里”。
                    masks[mr][mc] |= bit;
                    ++step;
                    lastRow = row;
                    lastCol = col;
                }
                if (row == second->row && col == second->col) {
                    break;
                }
                row += dr;
                col += dc;
            }

            // 根据行进方向选择箭头字符，箭头放在本段接近终点的位置。
            char arrow = '>';
            if (dr > 0) {
                arrow = 'v';
            } else if (dr < 0) {
                arrow = '^';
            } else if (dc < 0) {
                arrow = '<';
            }
            int ar = second->row - dr;
            int ac = second->col - dc;
            // 如果默认位置不是道路字符，就退回到本段最后画过的位置。
            if (ar < 1 || ac < 1 ||
                ar > static_cast<int>(result.lines.size()) ||
                ac > static_cast<int>(
                               result.lines[static_cast<std::size_t>(ar - 1)]
                                   .size()) ||
                !paintable(result.lines[static_cast<std::size_t>(ar - 1)]
                                         [static_cast<std::size_t>(ac - 1)])) {
                ar = lastRow;
                ac = lastCol;
            }
            if (ar >= 1 && ac >= 1 &&
                ar <= static_cast<int>(result.lines.size()) &&
                ac <= static_cast<int>(
                                result.lines[static_cast<std::size_t>(ar - 1)]
                                    .size()) &&
                paintable(result.lines[static_cast<std::size_t>(ar - 1)]
                                         [static_cast<std::size_t>(ac - 1)])) {
                arrows.push_back({ar, ac, arrow, idx});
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
                std::size_t ids[kMaxRoutes] = {0, 0};
                std::size_t count = 0;
                for (std::size_t idx = 0; idx < kMaxRoutes;
                     ++idx) {
                    if (mask & static_cast<unsigned char>(1u << idx)) {
                        ids[count++] = idx;
                    }
                }
                const int step = steps[row][col];
                const std::size_t pick =
                    step < 0 ? 0
                             : static_cast<std::size_t>(step) % count;
                result.roles[row][col] = routeRole(ids[pick]);
                continue;
            }
            for (std::size_t idx = 0; idx < kMaxRoutes; ++idx) {
                if (mask & static_cast<unsigned char>(1u << idx)) {
                    result.roles[row][col] = routeRole(idx);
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
    for (std::size_t idx = 0;
         idx < routes.size() && idx < kMaxRoutes; ++idx) {
        const std::vector<std::string>& nodes = routes[idx];
        if (nodes.empty()) {
            continue;
        }
        const Node* start = map.findNode(nodes.front());
        const Node* end = map.findNode(nodes.back());
        if (start) {
            put(start->row, start->col, 'S', Console::Blue, true);
        }
        if (end) {
            put(end->row, end->col, 'E', Console::Blue, true);
        }
    }

    return result;
}
