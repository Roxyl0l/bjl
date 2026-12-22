// Road.cpp
// Road 类的实现：构造函数和简单的读写接口。

#include "Road.h"

#include <utility>

namespace CuoGaoFeng {

// 构造函数：id/from/to/name 用 std::move 转移所有权，
// meters/open 是普通值，直接复制到成员变量。
Road::Road(std::string id, std::string from, std::string to, int meters,
           bool open, std::string name)
    : id_(std::move(id)),
      from_(std::move(from)),
      to_(std::move(to)),
      meters_(meters),
      open_(open),
      name_(std::move(name)) {}

// 以下 getter 均只返回成员变量的值或引用，没有额外逻辑。
const std::string& Road::id() const { return id_; }
const std::string& Road::from() const { return from_; }
const std::string& Road::to() const { return to_; }
const std::string& Road::name() const { return name_; }
int Road::meters() const { return meters_; }
bool Road::isOpen() const { return open_; }
// 以下 setter 均只修改对应的成员变量。
void Road::setOpen(bool open) { open_ = open; }
void Road::setMeters(int meters) { meters_ = meters; }
void Road::setName(std::string name) { name_ = std::move(name); }

} // namespace CuoGaoFeng
