#pragma once

#include <string>
#include <vector>

namespace CuoGaoFeng {

struct Comment {
    std::string id;
    std::string text;
};

class CommentManager {
public:
    bool load(const std::string& path, std::string& error);
    bool save(std::string& error) const;

    void printAll() const;
    bool add(const std::string& text);
    bool remove(const std::string& id);

private:
    std::string path_;
    std::vector<Comment> comments_;
};

} // namespace CuoGaoFeng
