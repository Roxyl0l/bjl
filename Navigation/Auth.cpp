#include "Auth.h"

#include <fstream>
#include <sstream>
#include <utility>

// 账号管理模块的实现。
namespace CuoGaoFeng {
namespace {

// 按一个分隔符把一行文本拆成多个字段。
// 例如 "admin,admin123,admin" 会拆成三个字符串。
std::vector<std::string> split(const std::string& line, char delimiter) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, delimiter)) {
        fields.push_back(field);
    }
    return fields;
}

// 把文件里的 role 字符串转换成枚举值。
UserRole parseRole(const std::string& role) {
    return role == "admin" ? UserRole::Admin : UserRole::Student;
}

} // namespace

bool AuthManager::load(const std::string& path, std::string& error) {
    // 记录文件路径，并清空上一次加载的账号。
    path_ = path;
    accounts_.clear();

    std::ifstream input(path);
    if (!input) {
        error = "无法打开账号文件：" + path;
        return false;
    }

    std::string line;
    // 第一行是表头 username,password,role，直接跳过。
    std::getline(input, line);
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        const auto fields = split(line, ',');
        if (fields.size() < 3 || fields[0].empty()) {
            continue;
        }
        // 每一行对应一个账号。
        accounts_.push_back({fields[0], fields[1], parseRole(fields[2])});
    }
    return true;
}

bool AuthManager::save(std::string& error) const {
    // 覆盖写入整个账号文件，先写表头再写每个账号。
    std::ofstream output(path_);
    if (!output) {
        error = "无法保存账号文件：" + path_;
        return false;
    }
    output << "username,password,role\n";
    for (const auto& account : accounts_) {
        output << account.username << ',' << account.password << ','
               << (account.role == UserRole::Admin ? "admin" : "student")
               << '\n';
    }
    return true;
}

bool AuthManager::authenticate(const std::string& username,
                              const std::string& password,
                              UserAccount& account) const {
    // 遍历内存中的账号列表，找到用户名和密码都匹配的账号。
    for (const auto& candidate : accounts_) {
        if (candidate.username == username && candidate.password == password) {
            // 把匹配到的账号复制给调用者，界面据此判断角色。
            account = candidate;
            return true;
        }
    }
    return false;
}

bool AuthManager::registerStudent(const std::string& username,
                                  const std::string& password,
                                  std::string& error) {
    // 检查用户名、密码是否为空。
    if (username.empty() || password.empty()) {
        error = "用户名和密码不能为空";
        return false;
    }
    // 项目用逗号分隔 CSV，所以账号信息里不能出现英文逗号。
    if (username.find(',') != std::string::npos ||
        password.find(',') != std::string::npos) {
        error = "用户名和密码不能包含英文逗号";
        return false;
    }
    // 用户名不能重复。
    for (const auto& account : accounts_) {
        if (account.username == username) {
            error = "用户名已经存在";
            return false;
        }
    }
    // 新账号统一注册为学生角色，并立即保存到文件。
    accounts_.push_back({username, password, UserRole::Student});
    return save(error);
}

} // namespace CuoGaoFeng
