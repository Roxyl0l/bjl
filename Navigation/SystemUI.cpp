#include "SystemUI.h"
#include "../Map/Console.h"

#include <iostream>
#include <utility>

namespace CuoGaoFeng {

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
        const std::string choice = Console::readLine("请选择：");
        if (!std::cin) {
            return;
        }
        if (choice == "0") {
            Console::clear();
            std::cout << "感谢使用错高峰。\n";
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
    std::cout << "错高峰 · 校园智能导航\n";
    std::cout << "当前读取 " << traffic_.service().schedule().students().size()
              << " 份后台学生课表。\n";
    std::cout << "后台课表来自 data/schedule.csv，登录账号来自 data/users.csv。\n";
    std::cout << "\n+-----------------------------------------------------------+\n";
    std::cout << "|                 错高峰 · 账号入口                        |\n";
    std::cout << "+-----------------------------------------------------------+\n";
    std::cout << "| [1] 登录       根据账号角色进入学生端或管理端             |\n";
    std::cout << "| [2] 注册       注册学生账号                               |\n";
    std::cout << "| [0] 退出                                                   |\n";
    std::cout << "+-----------------------------------------------------------+\n";
}

bool SystemUI::login(UserAccount& account) {
    const std::string username = Console::readLine("用户名：");
    const std::string password = Console::readLine("密码：");
    if (auth_.authenticate(username, password, account)) {
        std::cout << "登录成功，欢迎 " << account.username << "。\n";
        return true;
    }
    Console::clear();
    std::cout << "用户名或密码错误。\n";
    return false;
}

bool SystemUI::registerStudent() {
    std::cout << "\n-------------------- 注册学生账号 --------------------\n";
    const std::string username = Console::readLine("设置用户名：");
    const std::string password = Console::readLine("设置密码：");
    Console::clear();
    std::string error;
    if (!auth_.registerStudent(username, password, error)) {
        std::cout << "注册失败：" << error << '\n';
        return false;
    }
    std::cout << "注册成功，请返回登录。\n";
    return true;
}

void SystemUI::studentMenu(const UserAccount& account) {
    hasLastQuery_ = false;
    while (true) {
        Console::clear();
        campus_.display().printFullMap();
        printHome(account);
        const std::string choice = Console::readLine("请选择：");
        if (!std::cin || choice == "0") {
            return;
        }
        Console::clear();
        if (choice == "1") {
            navigate();
        } else if (choice == "2") {
            showRoadDetails();
            continue; // 详情页有自己的返回提示。
        } else if (choice == "3") {
            addComment();
        } else if (choice == "4") {
            traffic_.showAnnouncements();
        } else {
            std::cout << "请输入 0、1、2、3 或 4。\n";
        }
        Console::waitForEnter("按回车键返回学生端菜单……");
    }
}

void SystemUI::printHome(const UserAccount& account) const {
    std::cout << "\n+-----------------------------------------------------------+\n";
    std::cout << "|                 学 生 端 · 主 菜 单                      |\n";
    std::cout << "| 当前账号：" << account.username << "\n";
    std::cout << "+-----------------------------------------------------------+\n";
    std::cout << "| [1] 智能导航                                             |\n";
    std::cout << "|     输入时间、当前位置和目的地，在地图上查看方向路线       |\n";
    std::cout << "| [2] 道路详情                                             |\n";
    std::cout << "| [3] 发表评论                                             |\n";
    std::cout << "| [4] 查看公告                                             |\n";
    std::cout << "| [0] 退出当前账号                                         |\n";
    std::cout << "+-----------------------------------------------------------+\n";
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

    const RouteResult route =
        navigation_.findRoute(start, destination, snapshot);
    if (!route.reachable) {
        std::cout << "路线查询失败：" << route.error << '\n';
        return;
    }

    lastSnapshot_ = snapshot;
    lastRoute_ = route;
    hasLastQuery_ = true;

    Console::clear();
    std::cout << "\n查询时间：" << time << "，" << snapshot.slotName << '\n';
    std::cout << "当前位置：" << campus_.graph().describePlace(route.startPlace) << '\n';
    std::cout << "目的地：" << campus_.graph().describePlace(route.destinationPlace) << '\n';
    campus_.display().printRouteMap(campus_.graph(), route.nodes, traffic_.service().levelCodes(snapshot));
    traffic_.printTopCongestion(snapshot);
    printRouteSummary(route);
}

void SystemUI::showRoadDetails() {
    if (hasLastQuery_) {
        std::cout << "\n上一次推荐路线包含以下道路：\n";
        for (const std::string& roadId : lastRoute_.roads) {
            const Road* road = campus_.graph().findRoad(roadId);
            if (road) {
                printOneRoad(*road, &lastSnapshot_);
            }
        }
    } else {
        std::cout << "还没有导航查询。请输入时间以显示该时段的路口人数。\n";
        const std::string time = Console::readLine("请输入时间（HH:MM）：");
        TrafficSnapshot snapshot;
        std::string error;
        if (!traffic_.service().buildSnapshot(campus_.graph(), time, snapshot, error)) {
            std::cout << error << '\n';
            Console::waitForEnter("按回车键返回学生端菜单……");
            return;
        }
        lastSnapshot_ = snapshot;
        std::cout << snapshot.slotName << " 已载入。\n";
    }

    const std::string roadId =
        Console::readLine("输入道路编号查看评论，直接回车返回：");
    if (!roadId.empty()) {
        Console::clear();
        const Road* road = campus_.graph().findRoad(roadId);
        if (!road) {
            std::cout << "不存在道路 " << roadId << "。\n";
        } else {
            printOneRoad(*road, &lastSnapshot_);
            comments_.printForRoad(roadId);
        }
        Console::waitForEnter("按回车键返回学生端菜单……");
    }
}

void SystemUI::addComment() {
    const std::string roadId = Console::readLine("请输入要评论的道路编号：");
    const Road* road = campus_.graph().findRoad(roadId);
    if (!road) {
        std::cout << "不存在道路 " << roadId << "。\n";
        return;
    }
    const std::string text = Console::readLine("请输入评论内容：");
    if (text.empty() || text.find(',') != std::string::npos) {
        std::cout << "评论不能为空，也不能包含英文逗号。\n";
        return;
    }
    auto pending = comments_;
    pending.add(roadId, text);
    std::string error;
    if (!pending.save(error)) {
        std::cout << "评论未保存，原内容已保留。\n" << error << '\n';
        return;
    }
    comments_ = std::move(pending);
    std::cout << "评论已保存。\n";
}

void SystemUI::adminMenu(const UserAccount& account) {
    while (true) {
        Console::clear();
        std::cout << "\n+-----------------------------------------------------------+\n";
        std::cout << "|                 管 理 端 · 主 菜 单                      |\n";
        std::cout << "| 当前账号：" << account.username << "\n";
        std::cout << "+-----------------------------------------------------------+\n";
        std::cout << "[1] 查看指定时间的道路拥挤地图\n";
        std::cout << "[2] 查看和修改道路开放状态\n";
        std::cout << "[3] 公告管理（发布、修改、删除）\n";
        std::cout << "[4] 查看或删除评论\n";
        std::cout << "[0] 退出当前账号\n";
        std::cout << "+-----------------------------------------------------------+\n";
        const std::string choice = Console::readLine("请选择：");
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

void SystemUI::printRouteSummary(const RouteResult& route) const {
    std::cout << "\n+-------------------- 推荐路线 --------------------+\n";
    std::cout << "| 请沿地图中的 > < ^ v 方向箭头前进。             |\n";
    std::cout << "| S 表示起点，E 表示终点。                        |\n";
    std::cout << "+--------------------------------------------------+\n";
    std::cout << "起点：" << campus_.graph().describePlace(route.startPlace) << '\n';
    std::cout << "终点：" << campus_.graph().describePlace(route.destinationPlace) << '\n';
    std::cout << "路线方向：S >>> 推荐路线 >>> E\n";
    std::cout << "推荐道路：";
    std::string previousName;
    bool hasRoadName = false;
    for (const std::string& roadId : route.roads) {
        const Road* road = campus_.graph().findRoad(roadId);
        if (!road || road->name() == previousName) {
            continue;
        }
        if (hasRoadName) {
            std::cout << " -> ";
        }
        std::cout << road->name();
        previousName = road->name();
        hasRoadName = true;
    }
    if (!hasRoadName) {
        std::cout << "无道路名称";
    }
    std::cout << '\n';
    std::cout << "路线状态：已在上方地图中给原道路 -、| 上色并标出方向\n";
    std::cout << "总长度：" << route.distanceMeters << "米\n";
    std::cout << "拥挤避让代价：" << route.congestionPenalty << '\n';
    std::cout << "推荐理由：在当前时间段的开放道路中，综合道路长度和路口拥挤程度后代价最低。\n";
    std::cout << "--------------------------------------------------\n";
}

void SystemUI::printOneRoad(const Road& road,
                            const TrafficSnapshot* snapshot) const {
    std::cout << "\n道路 " << road.id() << "：" << road.name() << '\n';
    std::cout << "连接路口：" << road.from() << " <-> " << road.to() << '\n';
    std::cout << "长度：" << road.meters() << "米\n";
    std::cout << "状态：" << (road.isOpen() ? "开放" : "关闭") << '\n';
    if (snapshot) {
        const int firstCount = traffic_.service().countAt(*snapshot, road.from());
        const int secondCount = traffic_.service().countAt(*snapshot, road.to());
        std::cout << "当前时间段两端路口人数：" << firstCount << " / "
                  << secondCount << '\n';
    }
}

} // namespace CuoGaoFeng
