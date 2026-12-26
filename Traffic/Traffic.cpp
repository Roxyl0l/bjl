// 人流统计模块的实现：
// 主要流程：解析时间 -> 判断时段 -> 统计各路口人数 -> 按阈值判定拥堵等级。

#include "Traffic.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>


// 去掉字符串首尾的空白字符（空格、制表符、换行等）。
// 参数 value：待处理的字符串（按值传入）；返回：去掉首尾空白后的字符串。
static std::string trim(std::string value) {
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


// 加载课表文件。
// 参数 path：课表 TXT 路径；error：失败时写入错误原因；返回：true 表示加载成功。
// 实际的读取和校验由 StudentSchedule::load 完成。
bool TrafficService::loadSchedule(const std::string& path, std::string& error) {
    return schedule_.load(path, error);
}

// 把 "HH:MM" 格式的时间文本解析成从 0 点开始的分钟数（冒号也可输入中文全角“：”）。
// 参数 text：用户输入的时间文本；返回：分钟数，格式不合法时返回 -1。
// 主要步骤：去空白 -> 把中文冒号统一成英文冒号 -> 检查 5 个字符和冒号位置 -> 检查 4 位数字 -> 检查小时、分钟范围 -> 换算成分钟。
int TrafficService::parseTime(const std::string& text) {
    // 先去掉首尾空白，这样 " 11:30 " 也能被正确解析。
    std::string value = trim(text);
    // 中文输入法打出的全角冒号占 3 个字节，先统一成英文冒号再按原格式解析。
    const std::string chineseColon = "：";
    const std::size_t colonPosition = value.find(chineseColon);
    if (colonPosition != std::string::npos) {
        value.replace(colonPosition, chineseColon.size(), ":");
    }
    // 长度必须是 5，并且第 3 个字符是冒号，例如 "11:30"。
    if (value.size() != 5 || value[2] != ':') {
        return -1;
    }
    // 其余 4 个位置必须都是数字字符。
    if (!std::isdigit(static_cast<unsigned char>(value[0])) ||
        !std::isdigit(static_cast<unsigned char>(value[1])) ||
        !std::isdigit(static_cast<unsigned char>(value[3])) ||
        !std::isdigit(static_cast<unsigned char>(value[4]))) {
        return -1;
    }
    // 分别取出小时和分钟，并检查取值范围：小时 0~23，分钟 0~59。
    const int hour = std::stoi(value.substr(0, 2));
    const int minute = std::stoi(value.substr(3, 2));
    if (hour < 0 || hour > 23 || minute < 0 || minute > 59) {
        return -1;
    }
    // 统一换算成从 0 点开始的分钟数，便于后续比较。
    return hour * 60 + minute;
}

// 根据分钟数判断属于哪个时段。
// 参数 minutes：从 0 点开始的分钟数；返回：0~4 分别对应 T1~T5，-1 表示不在统计范围内。
// 五个时段：T1 早上 07:00-08:00，T2 上午 08:00-11:30，T3 中午 11:30-13:30，
//          T4 下午 13:30-17:00，T5 晚上 17:00-22:00。
// 注意：除 T5 的结束时间 22:00 外，各时段的结束时间都不包含在本时段内。
int TrafficService::slotForTime(int minutes) {
    // T1 早上：07:00 起，08:00 前。
    if (minutes >= 7 * 60 && minutes < 8 * 60) {
        return 0;
    }
    // T2 上午：08:00 起，11:30 前。
    if (minutes >= 8 * 60 && minutes < 11 * 60 + 30) {
        return 1;
    }
    // T3 中午：11:30 起，13:30 前。
    if (minutes >= 11 * 60 + 30 && minutes < 13 * 60 + 30) {
        return 2;
    }
    // T4 下午：13:30 起，17:00 前。
    if (minutes >= 13 * 60 + 30 && minutes < 17 * 60) {
        return 3;
    }
    // T5 晚上：17:00 起，22:00 前（包含 22:00）。
    if (minutes >= 17 * 60 && minutes <= 22 * 60) {
        return 4;
    }
    // 其他时间不在统计范围内。
    return -1;
}

// 返回时段编号对应的中文名称（带起止时间），方便界面显示。
// 参数 slot：时段编号；返回：时段名称，未知编号返回 "无课表时间段"。
std::string TrafficService::slotName(int slot) {
    switch (slot) {
    case 0:
        return "T1 早上（07:00-08:00）";
    case 1:
        return "T2 上午（08:00-11:30）";
    case 2:
        return "T3 中午（11:30-13:30）";
    case 3:
        return "T4 下午（13:30-17:00）";
    case 4:
        return "T5 晚上（17:00-22:00）";
    default:
        return "无课表时间段";
    }
}

// 把拥堵等级转成整数编码：Clear=0、Normal=1、Crowded=2。
int TrafficService::levelCode(CongestionLevel level) {
    return static_cast<int>(level);
}

// 根据输入时间和课表生成某一时刻的人流快照。
// 参数 map：校园地图（用于地点->路口映射以及获取全部节点）；
//      time：用户输入的时间，例如 "11:30"；
//      snapshot：生成的人流快照；error：失败时写入错误原因。
// 返回：true 表示生成成功；false 表示时间格式不对或不在 07:00~22:00 内。
// 主要步骤：
//   1. 解析时间并判断所属时段；
//   2. 清空快照，记录输入时间和时段信息；
//   3. 遍历学生，统计每人所在地点对应的路口；T3 中午额外统计上一时段的教学楼；
//   4. 根据学生总人数计算一般、拥挤阈值，给每个路口定级；
//   5. 没有学生经过的地图节点也标记为畅通。
bool TrafficService::buildSnapshot(const CampusMap& map,
                                   const std::string& time,
                                   TrafficSnapshot& snapshot,
                                   std::string& error) const {
    // 解析时间，格式不对时给出提示。
    const int minutes = parseTime(time);
    if (minutes < 0) {
        error = "时间格式应为 HH:MM（支持中文冒号 HH：MM），例如 11:30 或 11：30";
        return false;
    }
    // 判断时段，不在 07:00~22:00 内时给出提示。
    const int slot = slotForTime(minutes);
    if (slot < 0) {
        error = "当前版本只统计 07:00 到 22:00 的五个时间段";
        return false;
    }

    // 清空快照后重新填写，避免保留上一次的结果。
    snapshot = {};
    // 记录用户输入的时间、时段编号和时段名称。
    snapshot.time = time;
    snapshot.slot = slot;
    snapshot.slotName = slotName(slot);

    // 辅助 lambda：把某个地点所属的路口人数加 1。
    // 参数 placeId：地点编号；地点不存在时直接忽略。
    auto addPlace = [&map, &snapshot](const std::string& placeId) {
        // 在地图上查找地点，找不到就跳过。
        const Place* place = map.findPlace(placeId);
        if (!place) {
            return;
        }
        // 该地点所属路口的经过人数加 1。
        ++snapshot.counts[place->junctionNode];
    };

    // 遍历所有学生，统计他们当前时段所在地点对应的路口。
    for (const Student& student : schedule_.students()) {
        // 当前时段所在地点（例如上课时的教室、饭点时是食堂、休息时是宿舍）。
        addPlace(student.locationAt(slot));
        // 中午统计上一节课的教学楼位置和当前食堂位置，体现下课与就餐两端的人流。
        // 上一时段就是 T2（下标 1），locationAt(1) 读的是学生上午所在的教学楼。
        if (slot == 2) {
            addPlace(student.locationAt(1));
        }
    }

    // 阈值随实际后台学生数量动态变化，至少保留 4/8 的保底值。
    // (N*3+29)/30 相当于 N/10 向上取整，即约 10% 的学生经过就算“一般”；
    // (N*6+29)/30 相当于 N/5 向上取整，即约 20% 的学生经过就算“拥挤”。
    const long long total =
        static_cast<long long>(schedule_.students().size());
    // 一般阈值：至少 4 人，且不少于总人数的约 10%。
    const int normalLimit = static_cast<int>(
        std::max<long long>(4, (total * 3 + 29) / 30));
    // 拥挤阈值：至少 8 人，且不少于总人数的约 20%。
    const int crowdLimit = static_cast<int>(
        std::max<long long>(8, (total * 6 + 29) / 30));

    // 遍历有学生经过的路口，按人数和阈值判断拥堵等级。
    for (const auto& pair : snapshot.counts) {
        const int count = pair.second;
        CongestionLevel level = CongestionLevel::Clear;
        // 人数达到拥挤阈值时判为拥挤，否则达到一般阈值时判为一般。
        if (count >= crowdLimit) {
            level = CongestionLevel::Crowded;
        } else if (count >= normalLimit) {
            level = CongestionLevel::Normal;
        }
        snapshot.levels[pair.first] = level;
    }

    // 让没有学生经过的节点也有明确的畅通状态，便于绘图和管理端展示。
    for (const Node* node : map.allNodes()) {
        if (snapshot.levels.find(node->id) == snapshot.levels.end()) {
            snapshot.levels[node->id] = CongestionLevel::Clear;
            snapshot.counts[node->id] = 0;
        }
    }
    return true;
}

// 查询某个路口的拥堵等级。
// 参数 snapshot：人流快照；junctionNode：路口节点编号。
// 返回：该路口的拥堵等级；快照中没有记录时返回 Clear（畅通）。
CongestionLevel TrafficService::levelAt(
    const TrafficSnapshot& snapshot, const std::string& junctionNode) const {
    // 在 levels 中查找该路口，找不到就按畅通处理。
    const auto it = snapshot.levels.find(junctionNode);
    return it == snapshot.levels.end() ? CongestionLevel::Clear : it->second;
}

// 查询一条道路的拥堵等级：两端路口中较高的等级代表整段道路的状态。
CongestionLevel TrafficService::roadLevel(
    const TrafficSnapshot& snapshot, const Road& road) const {
    const CongestionLevel fromLevel = levelAt(snapshot, road.from());
    const CongestionLevel toLevel = levelAt(snapshot, road.to());
    return levelCode(fromLevel) >= levelCode(toLevel) ? fromLevel : toLevel;
}

// 把快照中所有路口的拥堵等级转成整数编码。
// 参数 snapshot：人流快照；返回：“路口节点编号 -> 等级整数”的映射，供地图绘制使用。
std::unordered_map<std::string, int> TrafficService::levelCodes(
    const TrafficSnapshot& snapshot) const {
    std::unordered_map<std::string, int> result;
    // 逐个路口转换等级枚举值。
    for (const auto& pair : snapshot.levels) {
        result[pair.first] = levelCode(pair.second);
    }
    return result;
}
