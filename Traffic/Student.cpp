// 学生与课表模块的实现：
// Student 负责保存单个学生信息，StudentSchedule 负责解析课表 CSV 文件。
// 课表解析的主要流程：打开文件 -> 校验表头 -> 逐行拆分字段 -> 校验每行 -> 存入学生列表。

#include "Student.h"

#include <cctype>
#include <fstream>
#include <sstream>

namespace CuoGaoFeng {

// 本文件内部使用的辅助函数，放在匿名命名空间中，避免被其他文件看到。
namespace {

// 去掉字符串首尾的空白字符（空格、制表符、换行等）。
// 参数 value：待处理的字符串（按值传入，函数内直接修改副本）。
// 返回：去掉首尾空白后的新字符串。
std::string trim(std::string value) {
    // 从末尾开始，逐个删除空白字符。
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) {
        value.pop_back();
    }
    // 再找到第一个非空白字符的位置，从该位置截取到字符串末尾。
    std::size_t start = 0;
    while (start < value.size() &&
           std::isspace(static_cast<unsigned char>(value[start]))) {
        ++start;
    }
    return value.substr(start);
}

// 按分隔符把一行 CSV 拆成多个字段，并对每个字段去掉首尾空白。
// 参数 line：CSV 的一行内容；delimiter：分隔符，本项目使用英文逗号 ','。
// 返回：拆分后的字段列表。
std::vector<std::string> split(const std::string& line, char delimiter) {
    std::vector<std::string> fields;
    // 用 stringstream 配合 getline，按分隔符依次读出每个字段。
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, delimiter)) {
        fields.push_back(trim(field));
    }
    // 如果行尾正好是分隔符，getline 不会产生最后一个空字段，这里手动补上。
    if (!line.empty() && line.back() == delimiter) {
        fields.emplace_back();
    }
    return fields;
}

} // namespace

// 构造函数：把传入的学号、姓名和地点数组移动到成员变量中，避免多余拷贝。
Student::Student(std::string id, std::string name,
                 std::array<std::string, 5> locations)
    : id_(std::move(id)),
      name_(std::move(name)),
      locations_(std::move(locations)) {}

// 返回学号。
const std::string& Student::id() const { return id_; }

// 返回姓名。
const std::string& Student::name() const { return name_; }

// 返回指定时段的地点编号；slot 必须是 0~4，越界时返回空字符串而不是报错。
const std::string& Student::locationAt(int slot) const {
    // 用一个静态空字符串作为越界时的返回值，保证返回的引用始终有效。
    static const std::string empty;
    // 检查下标是否在 0 到 locations_ 大小之间。
    if (slot < 0 || slot >= static_cast<int>(locations_.size())) {
        return empty;
    }
    // 下标合法时直接返回对应时段的地点编号。
    return locations_[static_cast<std::size_t>(slot)];
}

// 从课表 CSV 文件加载全部学生。
// 参数 path：课表文件路径；error：失败时写入错误原因。
// 返回：true 表示加载成功；false 表示打开失败、表头错误、某行格式错误或没有学生数据。
// 主要步骤：
//   1. 清空旧数据并打开文件；
//   2. 读取并校验表头；
//   3. 逐行校验并保存学生；
//   4. 确认至少有一名学生。
bool StudentSchedule::load(const std::string& path, std::string& error) {
    // 先清空上一次加载的数据，避免新旧数据混在一起。
    students_.clear();
    std::ifstream input(path);
    // 文件不存在或无法打开时，记录错误并返回失败。
    if (!input) {
        error = "无法打开课表文件：" + path;
        return false;
    }

    std::string line;
    // 第一行是表头，读不出来说明文件为空。
    if (!std::getline(input, line)) {
        error = "课表文件为空：" + path;
        return false;
    }

    // 按逗号拆分表头，并校验列数和第一列名称。
    const auto header = split(line, ',');
    if (header.size() != 7 || header[0] != "student_id") {
        error = "课表表头应为 student_id,name,T1,T2,T3,T4,T5：" + path;
        return false;
    }

    // 从第二行开始逐行读取学生数据，lineNumber 用于报错时指出行号。
    int lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        // 跳过空行。
        if (trim(line).empty()) {
            continue;
        }
        // 按逗号拆分当前行，并检查列数以及学号、姓名是否为空。
        const auto fields = split(line, ',');
        if (fields.size() != 7 || fields[0].empty() || fields[1].empty()) {
            error = "课表第 " + std::to_string(lineNumber) + " 行格式错误";
            return false;
        }
        // 第 3~7 列依次是 T1~T5 五个时段的地点编号。
        std::array<std::string, 5> locations{};
        for (int index = 0; index < 5; ++index) {
            locations[static_cast<std::size_t>(index)] =
                fields[static_cast<std::size_t>(index + 2)];
        }
        // 用这一行的字段创建学生并追加到列表末尾。
        students_.emplace_back(fields[0], fields[1], std::move(locations));
    }

    // 整个文件一个学生都没有时，也认为是加载失败。
    if (students_.empty()) {
        error = "课表中没有学生数据";
        return false;
    }
    return true;
}

// 返回已加载的学生列表（只读）。
const std::vector<Student>& StudentSchedule::students() const {
    return students_;
}

} // namespace CuoGaoFeng
