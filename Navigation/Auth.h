#pragma once

#include <string>
#include <vector>

// 账号模块：读取 users.csv，完成登录验证和学生注册。
namespace CuoGaoFeng {

// 用户角色。
enum class UserRole {
    Student,
    Admin
};

// 一个账号的信息。
struct UserAccount {
    std::string username;
    std::string password;
    UserRole role;

    // 默认创建学生账号。
    UserAccount() : role(UserRole::Student) {}
    // 用指定信息创建账号。
    UserAccount(const std::string& name, const std::string& pwd, UserRole userRole)
        : username(name), password(pwd), role(userRole) {}
};

// 账号管理器：负责从文件读取账号、校验登录和注册新账号。
class AuthManager {
public:
    // 读取账号文件。
    bool load(const std::string& path, std::string& error);
    // 把当前账号列表写回文件。
    bool save(std::string& error) const;

    // 检查用户名和密码，成功时把账号信息填入 account。
    bool authenticate(const std::string& username,
                     const std::string& password,
                     UserAccount& account) const;
    // 注册新的学生账号。
    bool registerStudent(const std::string& username,
                         const std::string& password,
                         std::string& error);

private:
    std::string path_;                    // 账号文件路径
    std::vector<UserAccount> accounts_;   // 内存中的全部账号
};

} // namespace CuoGaoFeng
