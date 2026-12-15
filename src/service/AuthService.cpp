#include "service/AuthService.h"

#include "common/Crypto.h"
#include "common/StringUtil.h"

#include <ctime>

namespace {
constexpr int kMaxFailures = 5;
constexpr int kLockSeconds = 5 * 60;
}

AuthService::AuthService(DataStore& store, LogService& log) : m_store(store), m_log(log)
{
}

std::string AuthService::hashFor(const Account& account, const std::string& password) const
{
    return util::hashPassword(account.salt, password);
}

std::unique_ptr<User> AuthService::buildUser(const Account& account) const
{
    const Role role = roleFromString(account.role);

    if (role == Role::Student) {
        const StudentRecord* record = m_store.findStudentByAccount(account.account);
        if (!record) throw AuthException("学生账号缺少对应的学生档案，请联系管理员");
        return std::make_unique<Student>(account.account, record->name, record->studentNo, record->gender,
                                         record->grade, record->classId, record->phone);
    }

    if (role == Role::Teacher) {
        const TeacherRecord* record = m_store.findTeacherByAccount(account.account);
        if (!record) throw AuthException("教师账号缺少对应的教师档案，请联系管理员");
        return std::make_unique<Teacher>(account.account, record->name, record->teacherNo, record->classIds);
    }

    return std::make_unique<Admin>(account.account, account.account == "admin" ? "系统管理员" : account.account);
}

std::unique_ptr<User> AuthService::login(const std::string& account, const std::string& password)
{
    Account* record = m_store.findAccount(account);
    if (!record) {
        m_log.write(account, Role::Student, "LOGIN", "账号", "DENIED", "账号不存在");
        throw AuthException("账号或密码错误");
    }

    if (!record->enabled) {
        m_log.write(account, roleFromString(record->role), "LOGIN", "账号", "DENIED", "账号已禁用");
        throw AuthException("该账号已被禁用，请联系管理员");
    }

    LockState& lock = m_locks[account];
    const std::time_t now = std::time(nullptr);
    if (lock.lockedUntil > now) {
        const int minutes = (int)((lock.lockedUntil - now) / 60) + 1;
        throw AuthException("账号已锁定，请 " + std::to_string(minutes) + " 分钟后再试");
    }

    if (hashFor(*record, password) != record->hash) {
        ++lock.failures;
        m_log.write(account, roleFromString(record->role), "LOGIN", "账号", "DENIED",
                    "密码错误，第 " + std::to_string(lock.failures) + " 次");
        if (lock.failures >= kMaxFailures) {
            lock.failures = 0;
            lock.lockedUntil = now + kLockSeconds;
            m_log.write(account, roleFromString(record->role), "LOGIN", "账号", "DENIED", "连续失败，锁定 5 分钟");
            throw AuthException("连续 5 次登录失败，账号已锁定 5 分钟");
        }
        const int left = kMaxFailures - lock.failures;
        throw AuthException("账号或密码错误，还可尝试 " + std::to_string(left) + " 次");
    }

    lock.failures = 0;
    lock.lockedUntil = 0;

    auto user = buildUser(*record);
    m_log.write(user->account(), user->role(), "LOGIN", "账号", "OK", "登录成功");
    return user;
}

void AuthService::changePassword(const User& user,
                                 const std::string& oldPassword,
                                 const std::string& newPassword)
{
    if (newPassword.size() < 6) {
        throw AuthException("新密码至少 6 位");
    }

    Account* record = m_store.findAccount(user.account());
    if (!record) throw NotFoundException("账号 " + user.account());

    if (hashFor(*record, oldPassword) != record->hash) {
        throw AuthException("原密码不正确");
    }

    record->salt = util::randomHex(8);
    record->hash = util::hashPassword(record->salt, newPassword);
    m_store.saveAccounts();
    m_log.write(user.account(), user.role(), "CHANGE_PASSWORD", "账号", "OK", "修改本人登录密码");
}
