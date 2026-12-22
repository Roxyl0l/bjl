#pragma once

#include <string>
#include <vector>

// 评论模块：保存和显示校园评论。
namespace CuoGaoFeng {

// 一条评论。
struct Comment {
    std::string id;
    std::string text;
};

// 评论管理器：从 comments.csv 加载评论并支持添加、删除和保存。
class CommentManager {
public:
    // 读取评论文件。
    bool load(const std::string& path, std::string& error);
    // 把当前评论写回文件。
    bool save(std::string& error) const;

    // 在终端输出全部评论。
    void printAll() const;
    // 新增一条评论。
    bool add(const std::string& text);
    // 按编号删除评论。
    bool remove(const std::string& id);

private:
    std::string path_;                   // 评论文件路径
    std::vector<Comment> comments_;      // 内存中的评论列表
};

} // namespace CuoGaoFeng
