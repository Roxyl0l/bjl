// 公告模块：
// Announcement 表示一条公告，AnnouncementManager 负责公告的读取、保存、
// 显示以及发布、修改、删除等管理操作。

#pragma once

#include <cstddef>
#include <string>
#include <vector>


// 一条公告：编号、标题和正文。
struct Announcement {
    // 公告编号，用字符串保存，方便和文件中的文本直接比较。
    std::string id;
    // 公告标题。
    std::string title;
    // 公告正文。
    std::string text;
};

// 公告管理器：把公告保存在内存的 announcements_ 中，
// 负责从 announcements.csv 读取、显示和增删改公告，并在需要时写回文件。
class AnnouncementManager {
public:
    // 从公告 CSV 文件读取公告。
    // 参数 path：公告文件路径；error：失败时写入错误原因。
    // 返回：true 表示读取成功；false 表示文件打不开。
    bool load(const std::string& path, std::string& error);
    // 把当前公告列表写回公告文件。
    // 参数 error：失败时写入错误原因；返回：true 表示保存成功。
    bool save(std::string& error) const;

    // 在控制台打印全部公告；没有公告时给出提示。
    void printAll() const;
    // 返回最近 count 条公告，最新的排在最前面。
    std::vector<Announcement> latest(std::size_t count) const;
    // 发布一条新公告，编号自动生成。
    // 参数 title/text：公告标题和正文；返回：true（当前实现总是成功）。
    bool add(const std::string& title, const std::string& text);
    // 按编号修改公告的标题和正文。
    // 返回：true 表示找到并修改成功；false 表示没有这个编号。
    bool modify(const std::string& id, const std::string& title,
                const std::string& text);
    // 按编号删除公告。
    // 返回：true 表示找到并删除成功；false 表示没有这个编号。
    bool remove(const std::string& id);

    // 设置公告文件的保存路径。
    void setPath(std::string path);

private:
    // 公告文件路径，load() 时会记住它，save() 时写回这个文件。
    std::string path_;
    // 内存中的公告列表，顺序和文件里的顺序一致。
    std::vector<Announcement> announcements_;
};

