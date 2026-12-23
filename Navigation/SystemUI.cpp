#include "SystemUI.h"
#include "../Map/Console.h"

#include <iostream>
#include <string>
#include <utility>
#include <vector>

// 界面总控模块：负责登录、学生端/管理端菜单，并调用账号、评论和导航模块。

// 面板内部文字宽度为 68 列。
constexpr int kPanelWidth = 68;
// 地图右侧公告栏内部文字宽度为 48 列，加上左右边框后总宽 50 列。
constexpr int kAnnouncementInnerWidth = 48;

// 把一段文字重复 count 次，用于生成边框的填充字符。
static std::string repeatText(const std::string& unit, int count) {
    std::string result;
    for (int i = 0; i < count; ++i) {
        result += unit;
    }
    return result;
}

// 生成菜单输入提示，例如“请选择 [0-4]：”。
static std::string panelPrompt(const std::string& text) {
    return "\n  > " + text;
}

// 输出面板的一行水平边框，例如 ╔══════╗。
static void printPanelEdge(const char* left, const char* right) {
    std::string line = left;
    line += repeatText("═", kPanelWidth);
    line += right;
    Console::writeColored(line, Console::Cyan);
    std::cout << '\n';
}

// 输出面板顶部、分隔线和底部边框。
static void printPanelTop() {
    printPanelEdge("╔", "╗");
}

static void printPanelDivider() {
    printPanelEdge("╠", "╣");
}

static void printPanelBottom() {
    printPanelEdge("╚", "╝");
}

// 输出一行面板内容，按照中文字符的实际宽度补齐空格。
static void printPanelLine(const std::string& text,
                           unsigned char color = Console::Default,
                           bool centered = false) {
    const int width = Console::textWidth(text);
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

// 输出身份认证页面下方的分隔线。
static void printInputDivider() {
    Console::writeColored("  " + repeatText("─", kPanelWidth) + "\n", Console::Gray);
}

// 输出带颜色的字段标签，然后读取用户输入。
static std::string readAuthField(const std::string& label) {
    Console::writeColored("  [ " + label + " ]  ", Console::Cyan);
    return Console::readLine("");
}

// 把秒数转换为“X分Y秒”或“X小时Y分”的形式。
static std::string formatDuration(int seconds) {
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

// 把路线经过的道路编号转换成道路名称序列。
static std::string routeRoadNames(const RouteResult& route,
                                  const CampusMap& map) {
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

// 三条路线在界面中分别使用青、绿、紫三种颜色。
static unsigned char routeDetailColor(std::size_t index) {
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

// 生成公告栏的一行边框。
static std::string announcementBorder(const char* left, const char* right) {
    return std::string(left) + repeatText("═", kAnnouncementInnerWidth) + right;
}

// 生成公告栏的一行内容，并按需要居中或左对齐。
static std::string announcementLine(const std::string& text,
                                    bool centered = false) {
    const int width = Console::textWidth(text);
    int padding = kAnnouncementInnerWidth - width;
    if (padding < 0) {
        padding = 0;
    }
    const int leftPadding = centered ? padding / 2 : 0;
    const int rightPadding = padding - leftPadding;
    return "║" +
           std::string(static_cast<std::size_t>(leftPadding), ' ') + text +
           std::string(static_cast<std::size_t>(rightPadding), ' ') + "║";
}

// 构建地图右侧的公告栏：显示最近公告，编号、标题和正文自动换行。
static std::vector<std::string> buildAnnouncementPanel(
    const std::vector<Announcement>& announcements) {
    std::vector<std::string> lines;
    lines.push_back(announcementBorder("╔", "╗"));
    lines.push_back(announcementLine("最新公告", true));
    lines.push_back(announcementBorder("╠", "╣"));
    if (announcements.empty()) {
        lines.push_back(announcementLine("暂无公告", true));
    } else {
        for (std::size_t i = 0; i < announcements.size(); ++i) {
            const Announcement& announcement = announcements[i];
            // 公告栏按显示顺序编号：1 表示最新一条，2、3 依次向旧。
            const std::string heading =
                "[" + std::to_string(i + 1) + "] " + announcement.title;
            const std::vector<std::string> headingLines =
                Console::wrapText(heading, kAnnouncementInnerWidth);
            for (const std::string& line : headingLines) {
                lines.push_back(announcementLine(line));
            }
            if (!announcement.text.empty()) {
                // 正文缩进两格，仍限制在公告栏内部宽度以内。
                const std::vector<std::string> textLines =
                    Console::wrapText(announcement.text,
                                      kAnnouncementInnerWidth - 2);
                for (const std::string& line : textLines) {
                    lines.push_back(announcementLine("  " + line));
                }
            }
            if (i + 1 < announcements.size()) {
                lines.push_back(announcementLine(""));
            }
        }
    }
    lines.push_back(announcementBorder("╚", "╝"));
    return lines;
}


// 构造时把外部地图、人流模块传给导航服务，导航服务只保存它们的引用。
SystemUI::SystemUI(MapModule& campus, TrafficModule& traffic)
    : campus_(campus), traffic_(traffic), navigation_(campus.graph(), traffic.service()) {}

// 加载评论文件和学生账号文件。
bool SystemUI::load(const std::string& directory, std::string& error) {
    return comments_.load(directory + "/comments.csv", error) &&
           auth_.load(directory + "/users.csv", error);
}

// 程序主循环：显示登录首页，根据用户选择进行登录或注册。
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
                // 根据账号角色进入学生端或管理端。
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

// 显示登录首页。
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

// 读取用户名和密码，并交给 AuthManager 验证。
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

// 显示注册页面，并调用 AuthManager 注册学生账号。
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

// 学生端主菜单。
void SystemUI::studentMenu(const UserAccount& account) {
    while (true) {
        Console::clear();
        campus_.display().printFullMapWithSidePanel(
            buildAnnouncementPanel(traffic_.recentAnnouncements(3)));
        printHome(account);
        const std::string choice = Console::readLine(panelPrompt("请选择 [0-4]："));
        if (!std::cin || choice == "0") {
            return;
        }
        Console::clear();
        if (choice == "1") {
            // 进入导航时先重新显示完整地图，再在下方显示导航输入内容。
            campus_.display().printFullMap();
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

// 显示学生端主菜单面板。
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

// 智能导航页面。
// 先读取时间并生成该时段的人流快照，再读取起点和终点，最后计算三条路线。
void SystemUI::navigate() {
    std::cout << "\n+-------------------- 智能导航 --------------------+\n";
    std::cout << "| 请输入三项信息，系统会在完整地图上绘制方向路线  |\n";
    std::cout << "+--------------------------------------------------+\n";
    const std::string time = Console::readLine("请输入时间（HH:MM）：");
    TrafficSnapshot snapshot;
    std::string error;
    // 根据输入时间统计该时段各路口人数，生成人流快照。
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
    // 第一条路线都无法到达时，说明起点和终点之间没有可用路线。
    if (!advice.routes[0].reachable) {
        const std::string& routeError = advice.routes[0].error;
        std::cout << "路线查询失败："
                  << (routeError.empty() ? "当前开放道路无法连接起点和终点"
                                         : routeError)
                  << '\n';
        return;
    }

    const RouteResult& firstRoute = advice.routes[0];
    Console::clear();
    std::cout << "\n查询时间：" << time << "，" << snapshot.slotName << '\n';
    std::cout << "当前位置：" << campus_.graph().describePlace(firstRoute.startPlace) << '\n';
    std::cout << "目的地：" << campus_.graph().describePlace(firstRoute.destinationPlace) << '\n';
    std::cout << "地图显示：青色=时间最短  绿色=道路长度最短  紫色=最不拥挤  共用路段按路线颜色交替\n";
    std::vector<std::vector<std::string>> routeNodes;
    // 按固定顺序保存三条路线的节点序列，地图中的颜色与方案编号对应。
    for (const RouteResult& route : advice.routes) {
        routeNodes.push_back(route.reachable
                                 ? route.nodes
                                 : std::vector<std::string>{});
    }
    campus_.display().printRouteMap(campus_.graph(), routeNodes,
                                   traffic_.service().levelCodes(snapshot));
    printRouteOptions(advice);

    // 显示三条路线后，可以输入编号只查看其中一条。
    while (true) {
        const std::string routeChoice =
            Console::readLine("\n输入要单独显示的路线编号 [1-3]（直接回车返回）：");
        if (routeChoice.empty() || routeChoice == "0") {
            return;
        }
        if (routeChoice != "1" && routeChoice != "2" &&
            routeChoice != "3") {
            std::cout << "请输入 1、2 或 3。\n";
            continue;
        }
        const std::size_t routeIndex =
            static_cast<std::size_t>(routeChoice[0] - '1');
        if (!advice.routes[routeIndex].reachable) {
            std::cout << "该路线方案不可用。\n";
            continue;
        }

        // 清屏后只把选中的路线画到地图上。
        Console::clear();
        std::cout << "\n当前仅显示："
                  << NavigationService::preferenceName(
                         advice.preferences[routeIndex])
                  << '\n';
        std::vector<std::vector<std::string>> singleRoute(3);
        singleRoute[routeIndex] = advice.routes[routeIndex].nodes;
        campus_.display().printRouteMap(campus_.graph(), singleRoute,
                                       traffic_.service().levelCodes(snapshot));
        printRouteDetail(advice, routeIndex);
        return;
    }
}

// 发表评论：先修改临时副本，保存成功后才替换内存中的数据。
void SystemUI::addComment() {
    const std::string text = Console::readLine("请输入评论内容：");
    // 评论内容不能为空，也不能包含 CSV 分隔符。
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

// 管理端主菜单。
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

// 管理端删除评论。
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

// 输出三条路线方案的具体信息。
void SystemUI::printRouteDetail(const RouteAdvice& advice,
                                std::size_t index) const {
    const RouteResult& route = advice.routes[index];
    Console::writeColored(
        "[" + std::to_string(index + 1) + "] " +
            NavigationService::preferenceName(advice.preferences[index]),
        routeDetailColor(index));
    std::cout << '\n';
    if (!route.reachable) {
        std::cout << "    方案不可用：" << route.error << '\n';
        return;
    }
    std::cout << "    预计用时：" << formatDuration(route.travelTimeSeconds) << '\n';
    std::cout << "    总长度：" << route.distanceMeters << "米\n";
    std::cout << "    拥挤避让代价：" << route.congestionPenalty << '\n';
    std::cout << "    经过道路：" << routeRoadNames(route, campus_.graph()) << '\n';
}

void SystemUI::printRouteOptions(const RouteAdvice& advice) const {
    std::cout << "\n==================== 路线方案 ====================\n";
    std::cout << "说明：三条路线已去重，后两条在避开与前序路线完全相同的路径后，按各自目标选择。\n";
    for (std::size_t i = 0; i < advice.routes.size(); ++i) {
        printRouteDetail(advice, i);
    }
}
