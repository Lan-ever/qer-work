#pragma once

#include "common/Exceptions.h"
#include "model/User.h"
#include "repository/DataStore.h"
#include "service/LogService.h"

#include <ctime>
#include <map>
#include <memory>
#include <string>

class AuthService
{
public:
    AuthService(DataStore& store, LogService& log);

    // 登录成功返回具体角色对象（Student / Teacher / Admin）
    std::unique_ptr<User> login(const std::string& account, const std::string& password);

    void changePassword(const User& user, const std::string& oldPassword, const std::string& newPassword);

private:
    struct LockState
    {
        int failures = 0;
        std::time_t lockedUntil = 0;
    };

    std::string hashFor(const Account& account, const std::string& password) const;
    std::unique_ptr<User> buildUser(const Account& account) const;

    DataStore& m_store;
    LogService& m_log;
    std::map<std::string, LockState> m_locks;
};

