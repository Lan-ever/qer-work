#pragma once

#include "model/Score.h"
#include "model/User.h"
#include "repository/DataStore.h"
#include "service/LogService.h"

#include <string>
#include <vector>

// 成绩业务：所有写操作都先校验权限与数据范围，再落盘。
class GradeService
{
public:
    GradeService(DataStore& store, LogService& log);

    void upsert(const User& actor, const std::string& studentNo, const std::string& courseId, double value,
                bool persist = true);
    void remove(const User& actor, const std::string& studentNo, const std::string& courseId);

    std::vector<Score> ofStudent(const std::string& studentNo) const;
    std::vector<Score> ofClass(const std::string& classId) const;

    double total(const std::string& studentNo) const;
    int count(const std::string& studentNo) const;
    double average(const std::string& studentNo) const;
    double scoreOf(const std::string& studentNo, const std::string& courseId, bool& found) const;

private:
    void checkScope(const User& actor, const StudentRecord& student) const;

    DataStore& m_store;
    LogService& m_log;
};
