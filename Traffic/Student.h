#pragma once

#include <array>
#include <string>
#include <vector>

// 学生与课表模块：
// Student 表示一名学生（学号、姓名和 T1~T5 五个时段的地点编号）；
// StudentSchedule 负责从课表 CSV 文件读取全部学生数据。

namespace CuoGaoFeng {

// 表示一名学生：保存学号、姓名，以及 5 个时段所在的地点编号。
class Student {
public:
    Student() = default;
    // 用学号、姓名和 5 个时段的地点编号创建一名学生。
    // 参数 id：学号；name：姓名；locations：T1~T5 五个时段的地点编号。
    Student(std::string id, std::string name,
            std::array<std::string, 5> locations);

    // 返回学号。
    const std::string& id() const;
    // 返回姓名。
    const std::string& name() const;
    // 返回指定时段（0 对应 T1，4 对应 T5）的地点编号；下标越界时返回空字符串。
    const std::string& locationAt(int slot) const;

private:
    // 学号。
    std::string id_;
    // 姓名。
    std::string name_;
    // T1~T5 五个时段所在的地点编号，下标 0~4 分别对应 T1~T5。
    std::array<std::string, 5> locations_{};
};

// 课表加载器：从课表 CSV 文件读取全部学生及其五个时段的地点。
// 文件第一行为表头 student_id,name,T1,T2,T3,T4,T5，之后每行是一名学生。
class StudentSchedule {
public:
    // 读取课表文件。
    // 参数 path：课表文件路径；error：失败时写入错误原因。
    // 返回：true 表示加载成功；false 表示文件打不开、表头或某行格式不对、没有学生数据。
    bool load(const std::string& path, std::string& error);
    // 返回已加载的学生列表（只读）。
    const std::vector<Student>& students() const;

private:
    // 保存从课表文件读到的全部学生。
    std::vector<Student> students_;
};

} // namespace CuoGaoFeng
