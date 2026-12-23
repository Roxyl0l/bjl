#pragma once

#include "../Map/MapModule.h"
#include "../Traffic/TrafficModule.h"
#include "Auth.h"
#include "Comment.h"
#include "Navigation.h"


// 成员三负责账号、导航、评论和菜单，地图及人流模块由 main.cpp 传入。
class SystemUI {
public:
    // 传入地图模块和人流模块，界面本身不负责它们的内部实现。
    SystemUI(MapModule& campus, TrafficModule& traffic);
    // 加载账号和评论数据。
    bool load(const std::string& directory, std::string& error);
    // 进入账号入口，开始整个程序的主循环。
    void run();

private:
    MapModule& campus_;                 // 地图与道路管理
    TrafficModule& traffic_;            // 人流统计与公告
    NavigationService navigation_;      // 路线计算
    AuthManager auth_;                  // 账号管理
    CommentManager comments_;           // 评论管理

    // 登录首页和账号操作。
    void printLoginScreen() const;
    bool login(UserAccount& account);
    bool registerStudent();

    // 学生端界面。
    void studentMenu(const UserAccount& account);
    void printHome(const UserAccount& account) const;

    // 管理端界面。
    void adminMenu(const UserAccount& account);

    // 功能页面。
    void navigate();
    void addComment();
    void commentManagement();
    // 输出三条路线方案。
    void printRouteOptions(const RouteAdvice& advice) const;
    // 输出其中一条路线的详细信息。
    void printRouteDetail(const RouteAdvice& advice, std::size_t index) const;
};

