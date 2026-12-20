#include "Road.h"

#include <utility>

namespace CuoGaoFeng {

Road::Road(std::string id, std::string from, std::string to, int meters,
           bool open, std::string name)
    : id_(std::move(id)),
      from_(std::move(from)),
      to_(std::move(to)),
      meters_(meters),
      open_(open),
      name_(std::move(name)) {}

const std::string& Road::id() const { return id_; }
const std::string& Road::from() const { return from_; }
const std::string& Road::to() const { return to_; }
const std::string& Road::name() const { return name_; }
int Road::meters() const { return meters_; }
bool Road::isOpen() const { return open_; }
void Road::setOpen(bool open) { open_ = open; }
void Road::setMeters(int meters) { meters_ = meters; }
void Road::setName(std::string name) { name_ = std::move(name); }

} // namespace CuoGaoFeng
