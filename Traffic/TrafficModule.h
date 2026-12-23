// 管理端人流与公告模块：
// TrafficModule 把课表人流统计和公告管理组合在一起，供管理端菜单调用。
// 登录账号不参与课表统计。

#pragma once

#include <cstddef>
#include "Announcement.h"
#include "Traffic.h"


// 前置声明地图模块，避免头文件相互包含；下面只使用它的引用。
class MapModule;

// 成员二管理后台课表、人流统计和公告。登录账号不参与课表统计。
// 职责：加载课表与公告数据、按时间查询并显示拥堵情况、显示和管理公告。
class TrafficModule {
public:
    // 加载数据目录下的课表文件和公告文件。
    // 参数 directory：数据目录路径；error：失败时写入错误原因。
    // 返回：true 表示课表和公告文件都加载成功；任一文件失败即返回 false。
    bool load(const std::string& directory, std::string& error);
    // 返回人流统计服务的只读引用，供其他模块查询人流数据。
    const TrafficService& service() const { return traffic_; }
    // 让用户输入时间，然后在地图上显示该时段的道路拥挤情况。
    // 参数 campus：校园地图模块，提供路网和地图绘制功能。
    void showTrafficForTime(const MapModule& campus) const;
    // 打印全部公告。
    void showAnnouncements() const;
    // 返回最近 count 条公告，最新的排在前面。
    std::vector<Announcement> recentAnnouncements(std::size_t count) const;
    // 进入公告管理菜单，可发布、修改或删除公告。
    void manageAnnouncements();

private:
    // 人流统计服务：保存课表并提供按时间统计人流的功能。
    TrafficService traffic_;
    // 公告管理器：保存公告并提供增删改查和保存功能。
    AnnouncementManager announcements_;

    // 执行一次公告操作（发布、修改或删除）。
    // 参数 choice：用户选择的菜单项，"1" 发布、"2" 修改、"3" 删除。
    void changeAnnouncement(const std::string& choice);
};

