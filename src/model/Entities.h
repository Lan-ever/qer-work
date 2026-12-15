#pragma once

#include <string>
#include <vector>

struct Account
{
    std::string account;
    std::string role;   // student / teacher / admin
    std::string salt;
    std::string hash;
    bool enabled = true;
};

struct StudentRecord
{
    std::string studentNo;
    std::string account;
    std::string name;
    std::string gender;
    std::string grade;
    std::string classId;
    std::string phone;
};

struct TeacherRecord
{
    std::string teacherNo;
    std::string account;
    std::string name;
    std::vector<std::string> classIds;
};

struct ClassRecord
{
    std::string id;
    std::string name;
    std::string grade;
    std::string headTeacherNo;
};

struct CourseRecord
{
    std::string id;
    std::string name;
    double credit = 0.0;
};
