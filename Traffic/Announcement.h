#pragma once

#include <string>
#include <vector>

namespace CuoGaoFeng {

struct Announcement {
    std::string id;
    std::string title;
    std::string text;
};

class AnnouncementManager {
public:
    bool load(const std::string& path, std::string& error);
    bool save(std::string& error) const;

    void printAll() const;
    bool add(const std::string& title, const std::string& text);
    bool modify(const std::string& id, const std::string& title,
                const std::string& text);
    bool remove(const std::string& id);

    void setPath(std::string path);

private:
    std::string path_;
    std::vector<Announcement> announcements_;
};

} // namespace CuoGaoFeng
