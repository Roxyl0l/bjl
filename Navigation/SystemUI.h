#pragma once

#include "../Map/MapModule.h"
#include "../Traffic/TrafficModule.h"
#include "Auth.h"
#include "Comment.h"
#include "Navigation.h"

namespace CuoGaoFeng {

// 成员三负责账号、导航、评论和菜单，地图及人流模块由 main.cpp 传入。
class SystemUI {
public:
    SystemUI(MapModule& campus, TrafficModule& traffic);
    bool load(const std::string& directory, std::string& error);
    void run();

private:
    MapModule& campus_;
    TrafficModule& traffic_;
    NavigationService navigation_;
    AuthManager auth_;
    CommentManager comments_;

    bool hasLastQuery_ = false;
    TrafficSnapshot lastSnapshot_;
    RouteResult lastRoute_;

    void printLoginScreen() const;
    bool login(UserAccount& account);
    bool registerStudent();
    void studentMenu(const UserAccount& account);
    void printHome(const UserAccount& account) const;
    void adminMenu(const UserAccount& account);

    void navigate();
    void showRoadDetails();
    void addComment();
    void commentManagement();
    void printRouteSummary(const RouteResult& route) const;
    void printOneRoad(const Road& road, const TrafficSnapshot* snapshot) const;
};

} // namespace CuoGaoFeng
