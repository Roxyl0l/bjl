#pragma once

#include "Announcement.h"
#include "Traffic.h"

namespace CuoGaoFeng {

class MapModule;

// 成员二管理后台课表、人流统计和公告。登录账号不参与课表统计。
class TrafficModule {
public:
    bool load(const std::string& directory, std::string& error);
    const TrafficService& service() const { return traffic_; }
    void showTrafficForTime(const MapModule& campus) const;
    void printTopCongestion(const TrafficSnapshot& snapshot) const;
    void showAnnouncements() const;
    void manageAnnouncements();

private:
    TrafficService traffic_;
    AnnouncementManager announcements_;

    void changeAnnouncement(const std::string& choice);
};

} // namespace CuoGaoFeng
