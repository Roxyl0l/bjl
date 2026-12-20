#pragma once

#include <string>
#include <vector>

namespace CuoGaoFeng {

enum class UserRole {
    Student,
    Admin
};

struct UserAccount {
    std::string username;
    std::string password;
    UserRole role = UserRole::Student;
};

class AuthManager {
public:
    bool load(const std::string& path, std::string& error);
    bool save(std::string& error) const;

    bool authenticate(const std::string& username,
                     const std::string& password,
                     UserAccount& account) const;
    bool registerStudent(const std::string& username,
                         const std::string& password,
                         std::string& error);

private:
    std::string path_;
    std::vector<UserAccount> accounts_;
};

} // namespace CuoGaoFeng
