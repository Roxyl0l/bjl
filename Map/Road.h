// Road.h
// 道路数据类：保存一条道路的编号、两端节点、长度、开放状态和名称。
// 这个类只负责存数据，不关心地图和寻路。

#pragma once

#include <string>

namespace CuoGaoFeng {

// 一条校园道路。id 是道路编号，from/to 是两端节点编号，
// meters 是长度（米），open 表示道路是否开放，name 是道路名称。
class Road {
public:
    Road() = default;
    // 用给定的字段创建一条道路。
    Road(std::string id, std::string from, std::string to, int meters,
         bool open, std::string name);

    // 下面是一组简单的读取接口，直接返回对应字段。
    const std::string& id() const;
    const std::string& from() const;
    const std::string& to() const;
    const std::string& name() const;
    int meters() const;
    bool isOpen() const;

    // 下面是一组简单的修改接口，直接修改对应字段。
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
