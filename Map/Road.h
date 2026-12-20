#pragma once

#include <string>

namespace CuoGaoFeng {

class Road {
public:
    Road() = default;
    Road(std::string id, std::string from, std::string to, int meters,
         bool open, std::string name);

    const std::string& id() const;
    const std::string& from() const;
    const std::string& to() const;
    const std::string& name() const;
    int meters() const;
    bool isOpen() const;
    void setOpen(bool open);
    void setMeters(int meters);
    void setName(std::string name);

private:
    std::string id_;
    std::string from_;
    std::string to_;
    int meters_ = 0;
    bool open_ = true;
    std::string name_;
};

} // namespace CuoGaoFeng
