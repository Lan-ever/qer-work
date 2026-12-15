#pragma once

#include <string>
#include <vector>

enum class Role
{
    Student,
    Teacher,
    Admin
};

std::string roleName(Role role);
Role roleFromString(const std::string& text);

enum class Permission
{
    ViewSelf,
    ExportSelf,
    ViewClass,
    EditScore,
    ManageStudent,
    ExportClass,
    ManageAccount,
    ManageData,
    ViewLog,
    ManageSystem
};

std::string permissionName(Permission permission);

// 用户抽象基类：登录后界面只持有 User*，用虚函数决定权限与工作台。
class User
{
public:
    User(std::string account, std::string name, Role role);
    virtual ~User() = default;

    const std::string& account() const { return m_account; }
    const std::string& name() const { return m_name; }
    Role role() const { return m_role; }

    virtual bool can(Permission permission) const = 0;
    virtual std::string homeTitle() const = 0;

protected:
    std::string m_account;
    std::string m_name;
    Role m_role;
};

class Student : public User
{
public:
    Student(std::string account,
            std::string name,
            std::string studentNo,
            std::string gender,
            std::string grade,
            std::string classId,
            std::string phone);

    bool can(Permission permission) const override;
    std::string homeTitle() const override { return "学生工作台"; }

    const std::string& studentNo() const { return m_studentNo; }
    const std::string& gender() const { return m_gender; }
    const std::string& grade() const { return m_grade; }
    const std::string& classId() const { return m_classId; }
    const std::string& phone() const { return m_phone; }

    void setPhone(const std::string& phone) { m_phone = phone; }

private:
    std::string m_studentNo;
    std::string m_gender;
    std::string m_grade;
    std::string m_classId;
    std::string m_phone;
};

class Teacher : public User
{
public:
    Teacher(std::string account,
            std::string name,
            std::string teacherNo,
            std::vector<std::string> classIds);

    bool can(Permission permission) const override;
    std::string homeTitle() const override { return "教师工作台"; }

    const std::string& teacherNo() const { return m_teacherNo; }
    const std::vector<std::string>& classIds() const { return m_classIds; }
    bool teaches(const std::string& classId) const;

private:
    std::string m_teacherNo;
    std::vector<std::string> m_classIds;
};

class Admin : public User
{
public:
    Admin(std::string account, std::string name) : User(std::move(account), std::move(name), Role::Admin) {}

    bool can(Permission) const override { return true; }
    std::string homeTitle() const override { return "管理员工作台"; }
};
