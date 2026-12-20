#include "Student.h"

#include <cctype>
#include <fstream>
#include <sstream>

namespace CuoGaoFeng {
namespace {

std::string trim(std::string value) {
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) {
        value.pop_back();
    }
    std::size_t start = 0;
    while (start < value.size() &&
           std::isspace(static_cast<unsigned char>(value[start]))) {
        ++start;
    }
    return value.substr(start);
}

std::vector<std::string> split(const std::string& line, char delimiter) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, delimiter)) {
        fields.push_back(trim(field));
    }
    if (!line.empty() && line.back() == delimiter) {
        fields.emplace_back();
    }
    return fields;
}

} // namespace

Student::Student(std::string id, std::string name,
                 std::array<std::string, 5> locations)
    : id_(std::move(id)),
      name_(std::move(name)),
      locations_(std::move(locations)) {}

const std::string& Student::id() const { return id_; }

const std::string& Student::name() const { return name_; }

const std::string& Student::locationAt(int slot) const {
    static const std::string empty;
    if (slot < 0 || slot >= static_cast<int>(locations_.size())) {
        return empty;
    }
    return locations_[static_cast<std::size_t>(slot)];
}

bool StudentSchedule::load(const std::string& path, std::string& error) {
    students_.clear();
    std::ifstream input(path);
    if (!input) {
        error = "无法打开课表文件：" + path;
        return false;
    }

    std::string line;
    if (!std::getline(input, line)) {
        error = "课表文件为空：" + path;
        return false;
    }

    const auto header = split(line, ',');
    if (header.size() != 7 || header[0] != "student_id") {
        error = "课表表头应为 student_id,name,T1,T2,T3,T4,T5：" + path;
        return false;
    }

    int lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (trim(line).empty()) {
            continue;
        }
        const auto fields = split(line, ',');
        if (fields.size() != 7 || fields[0].empty() || fields[1].empty()) {
            error = "课表第 " + std::to_string(lineNumber) + " 行格式错误";
            return false;
        }
        std::array<std::string, 5> locations{};
        for (int index = 0; index < 5; ++index) {
            locations[static_cast<std::size_t>(index)] =
                fields[static_cast<std::size_t>(index + 2)];
        }
        students_.emplace_back(fields[0], fields[1], std::move(locations));
    }

    if (students_.empty()) {
        error = "课表中没有学生数据";
        return false;
    }
    return true;
}

const std::vector<Student>& StudentSchedule::students() const {
    return students_;
}

} // namespace CuoGaoFeng
