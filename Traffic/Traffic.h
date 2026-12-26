// 人流统计模块：
// 1. CongestionLevel：路口拥堵等级；
// 2. TrafficSnapshot：某一时刻各路口的人数和拥堵等级快照；
// 3. TrafficService：读取课表，按时间统计经过各路口的人数并判定拥堵等级。

#pragma once

#include "../Map/CampusMap.h"
#include "Student.h"

#include <string>
#include <unordered_map>
#include <vector>


// 路口拥堵等级。
// Clear 表示畅通，Normal 表示一般（人流开始增多），Crowded 表示拥挤。
enum class CongestionLevel {
    // 畅通。
    Clear = 0,
    // 一般。
    Normal = 1,
    // 拥挤。
    Crowded = 2
};

// 某一时刻的人流快照：记录输入时间、所属时段，以及每个路口的人数和拥堵等级。
struct TrafficSnapshot {
    // 用户输入的原始时间文本，例如 "11:30"。
    std::string time;
    // 时段名称，例如 "T3 中午（11:30-13:30）"。
    std::string slotName;
    // 时段编号 0~4 分别对应 T1~T5，-1 表示还没有确定时段。
    int slot = -1;
    // 路口节点编号 -> 经过该路口的学生人数。
    std::unordered_map<std::string, int> counts;
    // 路口节点编号 -> 拥堵等级。
    std::unordered_map<std::string, CongestionLevel> levels;
};

// 人流统计服务：负责加载课表、解析时间、按路口统计人数并给出拥堵等级。
class TrafficService {
public:
    // 加载课表文件。
    // 参数 path：课表 TXT 路径；error：失败时写入错误原因；返回：true 表示加载成功。
    bool loadSchedule(const std::string& path, std::string& error);

    // 把 "HH:MM" 格式的时间文本解析成从 0 点开始的分钟数；冒号可用英文 : 或中文 ：，格式不合法时返回 -1。
    static int parseTime(const std::string& text);
    // 根据分钟数判断属于哪个时段，返回 0~4（对应 T1~T5）；不在统计范围内返回 -1。
    static int slotForTime(int minutes);
    // 返回时段的中文名称（带起止时间）；未知时段返回 "无课表时间段"。
    static std::string slotName(int slot);
    // 把拥堵等级转换成整数编号（0 畅通、1 一般、2 拥挤），方便地图模块使用。
    static int levelCode(CongestionLevel level);

    // 根据校园地图和输入时间生成某一时刻的人流快照。
    // 参数 map：校园地图，用于查找地点对应的路口以及获取全部节点；
    //      time：用户输入的时间，例如 "11:30"；
    //      snapshot：生成的人流快照；error：失败时写入错误原因。
    // 返回：true 表示成功；时间格式不对或不在 07:00~22:00 内时返回 false。
    bool buildSnapshot(const CampusMap& map, const std::string& time,
                       TrafficSnapshot& snapshot, std::string& error) const;

    // 查询某个路口的拥堵等级；快照中没有该路口时按“畅通”处理。
    CongestionLevel levelAt(const TrafficSnapshot& snapshot,
                            const std::string& junctionNode) const;
    // 查询一条道路的拥堵等级：取两端路口中较高的等级，与道路拥堵图着色一致。
    CongestionLevel roadLevel(const TrafficSnapshot& snapshot,
                              const Road& road) const;
    // 把所有路口的拥堵等级转成“路口编号 -> 整数等级”的表，供地图绘制使用。
    std::unordered_map<std::string, int> levelCodes(
        const TrafficSnapshot& snapshot) const;

private:
    // 保存从课表文件加载的学生列表。
    StudentSchedule schedule_;
};
