#include "model/User.h"

#include <algorithm>

std::string roleName(Role role)
{
    switch (role) {
    case Role::Student: return "学生";
    case Role::Teacher: return "教师";
    case Role::Admin: return "管理员";
    }
    return "未知";
}

Role roleFromString(const std::string& text)
{
    if (text == "student" || text == "学生") return Role::Student;
    if (text == "teacher" || text == "教师") return Role::Teacher;
    if (text == "admin" || text == "管理员") return Role::Admin;
    return Role::Student;
}

std::string permissionName(Permission permission)
{
    switch (permission) {
    case Permission::ViewSelf: return "查看本人信息";
    case Permission::ExportSelf: return "导出本人成绩";
    case Permission::ViewClass: return "查看班级数据";
    case Permission::EditScore: return "编辑成绩";
    case Permission::ManageStudent: return "管理班级学生";
    case Permission::ExportClass: return "导出班级报表";
    case Permission::ManageAccount: return "管理账号";
    case Permission::ManageData: return "维护基础数据";
    case Permission::ViewLog: return "查看操作日志";
    case Permission::ManageSystem: return "系统管理";
    }
    return "未知权限";
}

User::User(std::string account, std::string name, Role role)
    : m_account(std::move(account)), m_name(std::move(name)), m_role(role)
{
}

Student::Student(std::string account,
                 std::string name,
                 std::string studentNo,
                 std::string gender,
                 std::string grade,
                 std::string classId,
                 std::string phone)
    : User(std::move(account), std::move(name), Role::Student),
      m_studentNo(std::move(studentNo)),
      m_gender(std::move(gender)),
      m_grade(std::move(grade)),
      m_classId(std::move(classId)),
      m_phone(std::move(phone))
{
}

bool Student::can(Permission permission) const
{
    return permission == Permission::ViewSelf || permission == Permission::ExportSelf;
}

Teacher::Teacher(std::string account,
                 std::string name,
                 std::string teacherNo,
                 std::vector<std::string> classIds)
    : User(std::move(account), std::move(name), Role::Teacher),
      m_teacherNo(std::move(teacherNo)),
      m_classIds(std::move(classIds))
{
}

bool Teacher::can(Permission permission) const
{
    switch (permission) {
    case Permission::ViewClass:
    case Permission::EditScore:
    case Permission::ManageStudent:
    case Permission::ExportClass:
        return true;
    default:
        return false;
    }
}

bool Teacher::teaches(const std::string& classId) const
{
    return std::find(m_classIds.begin(), m_classIds.end(), classId) != m_classIds.end();
}
