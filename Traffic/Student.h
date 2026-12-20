#pragma once

#include <array>
#include <string>
#include <vector>

namespace CuoGaoFeng {

class Student {
public:
    Student() = default;
    Student(std::string id, std::string name,
            std::array<std::string, 5> locations);

    const std::string& id() const;
    const std::string& name() const;
    const std::string& locationAt(int slot) const;

private:
    std::string id_;
    std::string name_;
    std::array<std::string, 5> locations_{};
};

class StudentSchedule {
public:
    bool load(const std::string& path, std::string& error);
    const std::vector<Student>& students() const;

private:
    std::vector<Student> students_;
};

} // namespace CuoGaoFeng
