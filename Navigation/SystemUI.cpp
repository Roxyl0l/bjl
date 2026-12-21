#include "SystemUI.h"
#include "../Map/Console.h"

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace CuoGaoFeng {
namespace {

constexpr int kPanelWidth = 68;

bool isWideCodePoint(unsigned int codePoint) {
    return (codePoint >= 0x1100 && codePoint <= 0x115F) ||
           (codePoint >= 0x2E80 && codePoint <= 0x303E) ||
           (codePoint >= 0x3041 && codePoint <= 0x33FF) ||
           (codePoint >= 0x3400 && codePoint <= 0x4DBF) ||
           (codePoint >= 0x4E00 && codePoint <= 0x9FFF) ||
           (codePoint >= 0xA000 && codePoint <= 0xA4CF) ||
           (codePoint >= 0xAC00 && codePoint <= 0xD7A3) ||
           (codePoint >= 0xF900 && codePoint <= 0xFAFF) ||
           (codePoint >= 0xFE10 && codePoint <= 0xFE19) ||
           (codePoint >= 0xFE30 && codePoint <= 0xFE6F) ||
           (codePoint >= 0xFF00 && codePoint <= 0xFF60) ||
           (codePoint >= 0xFFE0 && codePoint <= 0xFFE6);
}

int displayWidth(const std::string& text) {
    int width = 0;
    for (std::size_t i = 0; i < text.size();) {
        const unsigned char first = static_cast<unsigned char>(text[i]);
        if (first < 0x80) {
            ++width;
            ++i;
            continue;
        }

        int extra = 1;
        unsigned int codePoint = first;
        if ((first & 0xE0) == 0xC0) {
            extra = 1;
            codePoint = first & 0x1F;
        } else if ((first & 0xF0) == 0xE0) {
            extra = 2;
            codePoint = first & 0x0F;
        } else if ((first & 0xF8) == 0xF0) {
            extra = 3;
            codePoint = first & 0x07;
        } else {
            ++i;
            continue;
        }
        if (i + static_cast<std::size_t>(extra) + 1 > text.size()) {
            break;
        }
        for (int k = 1; k <= extra; ++k) {
            codePoint = (codePoint << 6) |
                        (static_cast<unsigned char>(text[i + static_cast<std::size_t>(k)]) & 0x3F);
        }
        width += isWideCodePoint(codePoint) ? 2 : 1;
        i += static_cast<std::size_t>(extra) + 1;
    }
    return width;
}

std::string repeatText(const std::string& unit, int count) {
    std::string result;
    for (int i = 0; i < count; ++i) {
        result += unit;
    }
    return result;
}

std::string panelPrompt(const std::string& text) {
    return "\n  > " + text;
}

void printPanelEdge(const char* left, const char* right) {
    std::string line = left;
    line += repeatText("═", kPanelWidth);
    line += right;
    Console::writeColored(line, Console::Cyan);
    std::cout << '\n';
}

void printPanelTop() {
    printPanelEdge("╔", "╗");
}

void printPanelDivider() {
    printPanelEdge("╠", "╣");
}

void printPanelBottom() {
    printPanelEdge("╚", "╝");
}

void printPanelLine(const std::string& text,
                    unsigned char color = Console::Default,
                    bool centered = false) {
    const int width = displayWidth(text);
    int padding = kPanelWidth - width;
    if (padding < 0) {
        padding = 0;
    }
    const int leftPadding = centered ? padding / 2 : 0;
    const int rightPadding = padding - leftPadding;
    Console::writeColored("║", Console::Cyan);
    Console::writeColored(
        std::string(static_cast<std::size_t>(leftPadding), ' ') + text +
            std::string(static_cast<std::size_t>(rightPadding), ' '),
        color);
    Console::writeColored("║", Console::Cyan);
    std::cout << '\n';
}

void printInputDivider() {
    Console::writeColored("  " + repeatText("─", kPanelWidth) + "\n", Console::Gray);
}

std::string readAuthField(const std::string& label) {
    Console::writeColored("  [ " + label + " ]  ", Console::Cyan);
    return Console::readLine("");
}

std::string formatDuration(int seconds) {
    if (seconds < 60) {
        return std::to_string(seconds) + "秒";
    }
    const int minutes = seconds / 60;
    const int remainSeconds = seconds % 60;
    if (minutes < 60) {
        return std::to_string(minutes) + "分" +
               std::to_string(remainSeconds) + "秒";
    }
    const int hours = minutes / 60;
    const int remainMinutes = minutes % 60;
    return std::to_string(hours) + "小时" +
           std::to_string(remainMinutes) + "分";
}

std::string routeRoadNames(const RouteResult& route, const CampusMap& map) {
    std::string result;
    std::string previousName;
    for (const std::string& roadId : route.roads) {
        const Road* road = map.findRoad(roadId);
        if (!road || road->name() == previousName) {
            continue;
        }
        if (!result.empty()) {
            result += " -> ";
        }
        result += road->name();
        previousName = road->name();
    }
    return result.empty() ? "无道路名称" : result;
}

unsigned char routeDetailColor(std::size_t index) {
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
}

} // namespace

SystemUI::SystemUI(MapModule& campus, TrafficModule& traffic)
    : campus_(campus), traffic_(traffic), navigation_(campus.graph(), traffic.service()) {}

bool SystemUI::load(const std::string& directory, std::string& error) {
    return comments_.load(directory + "/comments.csv", error) &&
           auth_.load(directory + "/users.csv", error);
}

void SystemUI::run() {
    while (true) {
        Console::clear();
        printLoginScreen();
        const std::string choice = Console::readLine(panelPrompt("请选择 [0-2]："));
        if (!std::cin) {
            return;
        }
        if (choice == "0") {
            Console::clear();
            Console::writeColored("  感谢使用错高峰，祝你一路畅通。\n", Console::Cyan);
            return;
        }
        Console::clear();
        if (choice == "1") {
            UserAccount account;
            if (login(account)) {
                if (account.role == UserRole::Admin) {
                    adminMenu(account);
                } else {
                    studentMenu(account);
                }
                continue;
            }
        } else if (choice == "2") {
            registerStudent();
        } else {
            std::cout << "请输入 0、1 或 2。\n";
        }
        Console::waitForEnter("按回车键返回账号入口……");
    }
}

void SystemUI::printLoginScreen() const {
    std::cout << '\n';
    printPanelTop();
    printPanelLine("");
    printPanelLine("错  高  峰", Console::Yellow, true);
    printPanelLine("校园智能导航系统", Console::Cyan, true);
    printPanelLine("");
    printPanelLine("实时人流感知  /  智能路线规划  /  校园评论互动", Console::Gray, true);
    printPanelDivider();
    printPanelLine("");
    printPanelLine("  [1]  登录   进入学生端 / 管理端", Console::Green);
    printPanelLine("  [2]  注册   创建学生账号", Console::Yellow);
    printPanelLine("  [0]  退出   结束本次使用", Console::Gray);
    printPanelLine("");
    printPanelDivider();
    printPanelLine("浙江农林大学  |  东湖校区", Console::Gray, true);
    printPanelBottom();
}

bool SystemUI::login(UserAccount& account) {
    std::cout << '\n';
    printPanelTop();
    printPanelLine("");
    printPanelLine("身 份 认 证", Console::Cyan, true);
    printPanelLine("A C C O U N T   S I G N - I N", Console::Gray, true);
    printPanelLine("");
    printPanelDivider();
    printPanelLine("  欢迎回来，请登录后进入校园导航系统。");
    printPanelLine("");
    printPanelLine("  演示账号", Console::Yellow);
    printPanelLine("    学生    student  /  123456");
    printPanelLine("    管理员  admin    /  admin123");
    printPanelLine("");
    printPanelLine("  演示环境：密码以明文显示，请只使用模拟密码。", Console::Gray);
    printPanelBottom();
    std::cout << '\n';
    printInputDivider();
    const std::string username = readAuthField("用户名");
    const std::string password = readAuthField("密  码");
    if (auth_.authenticate(username, password, account)) {
        return true;
    }
    Console::clear();
    std::cout << '\n';
    Console::writeColored("  [ 认证失败 ]\n", Console::Red);
    std::cout << "  用户名或密码错误，请重新核对后返回重试。\n";
    return false;
}

bool SystemUI::registerStudent() {
    std::cout << '\n';
    printPanelTop();
    printPanelLine("");
    printPanelLine("注 册 学 生 账 号", Console::Cyan, true);
    printPanelLine("C R E A T E   A C C O U N T", Console::Gray, true);
    printPanelLine("");
    printPanelDivider();
    printPanelLine("  创建你的校园导航学生账号。");
    printPanelLine("");
    printPanelLine("  用户名和密码不能为空，不能包含英文逗号。", Console::Gray);
    printPanelLine("  用户名不能与已有账号重复。", Console::Gray);
    printPanelLine("  注册成功后请返回账号入口登录。", Console::Gray);
    printPanelBottom();
    std::cout << '\n';
    printInputDivider();
    const std::string username = readAuthField("用户名");
    const std::string password = readAuthField("密  码");
    Console::clear();
    std::string error;
    if (!auth_.registerStudent(username, password, error)) {
        Console::writeColored("  [ 注册失败 ]\n", Console::Red);
        std::cout << "  " << error << '\n';
        return false;
    }
    Console::writeColored("  [ 注册成功 ]\n", Console::Green);
    std::cout << "  学生账号已创建，请返回账号入口登录。\n";
    return true;
}

void SystemUI::studentMenu(const UserAccount& account) {
    while (true) {
        Console::clear();
        campus_.display().printFullMap();
        printHome(account);
        const std::string choice = Console::readLine(panelPrompt("请选择 [0-4]："));
        if (!std::cin || choice == "0") {
            return;
        }
        Console::clear();
        if (choice == "1") {
            navigate();
        } else if (choice == "2") {
            addComment();
        } else if (choice == "3") {
            comments_.printAll();
        } else if (choice == "4") {
            traffic_.showAnnouncements();
        } else {
            std::cout << "请输入 0、1、2、3 或 4。\n";
        }
        Console::waitForEnter("按回车键返回学生端菜单……");
    }
}

void SystemUI::printHome(const UserAccount& account) const {
    std::cout << '\n';
    printPanelTop();
    printPanelLine("学 生 端  /  主 菜 单", Console::Cyan, true);
    printPanelLine("当前账号：" + account.username, Console::Gray, true);
    printPanelDivider();
    printPanelLine("  [1]  智能导航", Console::Green);
    printPanelLine("       输入时间、当前位置和目的地，在地图上查看方向路线", Console::Gray);
    printPanelLine("  [2]  发表评论", Console::Green);
    printPanelLine("  [3]  查看评论", Console::Green);
    printPanelLine("  [4]  查看公告", Console::Green);
    printPanelLine("  [0]  退出当前账号", Console::Gray);
    printPanelBottom();
}

void SystemUI::navigate() {
    std::cout << "\n+-------------------- 智能导航 --------------------+\n";
    std::cout << "| 请输入三项信息，系统会在完整地图上绘制方向路线  |\n";
    std::cout << "+--------------------------------------------------+\n";
    const std::string time = Console::readLine("请输入时间（HH:MM）：");
    TrafficSnapshot snapshot;
    std::string error;
    if (!traffic_.service().buildSnapshot(campus_.graph(), time, snapshot, error)) {
        std::cout << error << '\n';
        return;
    }

    const std::string start = Console::readLine("请输入当前位置（例如 C1、J4、JX）：");
    const std::string destination =
        Console::readLine("请输入目的地（例如 C1、J4、JX）：");
    if (start.empty() || destination.empty()) {
        std::cout << "当前位置和目的地不能为空。\n";
        return;
    }

    const RouteAdvice advice =
        navigation_.recommendRoutes(start, destination, snapshot);
    if (advice.recommended < 0) {
        const std::string& routeError = advice.routes[0].error;
        std::cout << "路线查询失败："
                  << (routeError.empty() ? "当前开放道路无法连接起点和终点"
                                         : routeError)
                  << '\n';
        return;
    }

    const RouteResult& recommended = advice.routes[advice.recommended];
    Console::clear();
    std::cout << "\n查询时间：" << time << "，" << snapshot.slotName << '\n';
    std::cout << "当前位置：" << campus_.graph().describePlace(recommended.startPlace) << '\n';
    std::cout << "目的地：" << campus_.graph().describePlace(recommended.destinationPlace) << '\n';
    std::cout << "地图显示：青色=时间最短  绿色=道路长度最短  紫色=最不拥挤  共用路段按路线颜色交替\n";
    std::vector<std::vector<std::string>> routeNodes;
    for (const RouteResult& route : advice.routes) {
        routeNodes.push_back(route.reachable
                                 ? route.nodes
                                 : std::vector<std::string>{});
    }
    campus_.display().printRouteMap(campus_.graph(), routeNodes,
                                   traffic_.service().levelCodes(snapshot));
    printRouteOptions(advice);
}

void SystemUI::addComment() {
    const std::string text = Console::readLine("请输入评论内容：");
    if (text.empty() || text.find(',') != std::string::npos) {
        std::cout << "评论不能为空，也不能包含英文逗号。\n";
        return;
    }
    auto pending = comments_;
    pending.add(text);
    std::string error;
    if (!pending.save(error)) {
        std::cout << "评论未保存，原内容已保留。\n" << error << '\n';
        return;
    }
    comments_ = std::move(pending);
    std::cout << "评论已发布。\n";
}

void SystemUI::adminMenu(const UserAccount& account) {
    while (true) {
        Console::clear();
        std::cout << '\n';
        printPanelTop();
        printPanelLine("管 理 端  /  主 菜 单", Console::Cyan, true);
        printPanelLine("当前账号：" + account.username, Console::Gray, true);
        printPanelDivider();
        printPanelLine("  [1]  查看指定时间的道路拥挤地图", Console::Green);
        printPanelLine("  [2]  查看和修改道路开放状态", Console::Green);
        printPanelLine("  [3]  公告管理（发布、修改、删除）", Console::Green);
        printPanelLine("  [4]  查看或删除评论", Console::Green);
        printPanelLine("  [0]  退出当前账号", Console::Gray);
        printPanelBottom();
        const std::string choice = Console::readLine(panelPrompt("请选择 [0-4]："));
        if (!std::cin || choice == "0") {
            return;
        }
        Console::clear();
        if (choice == "1") {
            traffic_.showTrafficForTime(campus_);
            Console::waitForEnter("按回车键返回管理端菜单……");
        } else if (choice == "2") {
            campus_.manageRoads();
        } else if (choice == "3") {
            traffic_.manageAnnouncements();
        } else if (choice == "4") {
            commentManagement();
        } else {
            std::cout << "请输入 0、1、2、3 或 4。\n";
            Console::waitForEnter("按回车键返回管理端菜单……");
        }
    }
}

void SystemUI::commentManagement() {
    comments_.printAll();
    const std::string id = Console::readLine("输入评论编号删除，直接回车返回：");
    if (id.empty()) {
        return;
    }
    Console::clear();
    auto pending = comments_;
    std::string error;
    if (!pending.remove(id)) {
        std::cout << "没有找到该评论。\n";
    } else if (!pending.save(error)) {
        std::cout << "评论未保存，原内容已保留。\n" << error << '\n';
    } else {
        comments_ = std::move(pending);
        std::cout << "评论已删除。\n";
    }
    Console::waitForEnter("按回车键返回管理端菜单……");
}

void SystemUI::printRouteOptions(const RouteAdvice& advice) const {
    std::cout << "\n==================== 路线方案 ====================\n";
    std::cout << "说明：三条路线已去重，后两条在避开与前序路线完全相同的路径后，按各自目标选择。\n";
    for (std::size_t i = 0; i < advice.routes.size(); ++i) {
        const RouteResult& route = advice.routes[i];
        Console::writeColored(
            "[" + std::to_string(i + 1) + "] " +
                NavigationService::preferenceName(advice.preferences[i]),
            routeDetailColor(i));
        if (static_cast<int>(i) == advice.recommended) {
            Console::writeColored("  [最推荐]", Console::Yellow);
        }
        std::cout << '\n';
        if (!route.reachable) {
            std::cout << "    方案不可用：" << route.error << '\n';
            continue;
        }
        std::cout << "    预计用时：" << formatDuration(route.travelTimeSeconds) << '\n';
        std::cout << "    总长度：" << route.distanceMeters << "米\n";
        std::cout << "    拥挤避让代价：" << route.congestionPenalty << '\n';
        std::cout << "    经过道路：" << routeRoadNames(route, campus_.graph()) << '\n';
    }
    if (advice.recommended >= 0) {
        const RouteResult& recommended = advice.routes[advice.recommended];
        std::cout << "==================================================\n";
        std::cout << "最推荐：";
        Console::writeColored(
            NavigationService::preferenceName(
                advice.preferences[advice.recommended]),
            routeDetailColor(advice.recommended));
        std::cout << "（" << formatDuration(recommended.travelTimeSeconds) << "，"
                  << recommended.distanceMeters << "米）\n";
        std::cout << "推荐理由：预计用时最短；若用时相同，优先选择拥挤避让代价更低、总长度更短的方案。\n";
    }
}

} // namespace CuoGaoFeng
