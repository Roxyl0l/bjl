#include "Auth.h"

#include <fstream>
#include <sstream>
#include <utility>

namespace CuoGaoFeng {
namespace {

std::vector<std::string> split(const std::string& line, char delimiter) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, delimiter)) {
        fields.push_back(field);
    }
    return fields;
}

UserRole parseRole(const std::string& role) {
    return role == "admin" ? UserRole::Admin : UserRole::Student;
}

} // namespace

bool AuthManager::load(const std::string& path, std::string& error) {
    path_ = path;
    accounts_.clear();

    std::ifstream input(path);
    if (!input) {
        error = "无法打开账号文件：" + path;
        return false;
    }

    std::string line;
    std::getline(input, line);
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        const auto fields = split(line, ',');
        if (fields.size() < 3 || fields[0].empty()) {
            continue;
        }
        accounts_.push_back({fields[0], fields[1], parseRole(fields[2])});
    }
    return true;
}

bool AuthManager::save(std::string& error) const {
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
    for (const auto& candidate : accounts_) {
        if (candidate.username == username && candidate.password == password) {
            account = candidate;
            return true;
        }
    }
    return false;
}

bool AuthManager::registerStudent(const std::string& username,
                                  const std::string& password,
                                  std::string& error) {
    if (username.empty() || password.empty()) {
        error = "用户名和密码不能为空";
        return false;
    }
    if (username.find(',') != std::string::npos ||
        password.find(',') != std::string::npos) {
        error = "用户名和密码不能包含英文逗号";
        return false;
    }
    for (const auto& account : accounts_) {
        if (account.username == username) {
            error = "用户名已经存在";
            return false;
        }
    }
    accounts_.push_back({username, password, UserRole::Student});
    return save(error);
}

} // namespace CuoGaoFeng
