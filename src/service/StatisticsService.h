#pragma once

#include "repository/DataStore.h"

#include <string>
#include <vector>

struct CourseStat
{
    std::string courseId;
    std::string courseName;
    int count = 0;
    double sum = 0.0;
    double average = 0.0;
    double maximum = 0.0;
    double minimum = 0.0;
    int passCount = 0;
    int failCount = 0;
    double passRate = 0.0;
};

struct RankRow
{
    std::string studentNo;
    std::string name;
    double total = 0.0;
    double average = 0.0;
    int rank = 0;
};

class StatisticsService
{
public:
    explicit StatisticsService(DataStore& store);

    CourseStat courseStat(const std::string& classId, const std::string& courseId) const;
    std::vector<CourseStat> classStats(const std::string& classId) const;

    // 总分/平均分排名；desc = true 为降序（高分在前）
    std::vector<RankRow> rankByTotal(const std::string& classId, bool desc = true) const;
    // 单科排名，只统计有该科成绩的学生
    std::vector<RankRow> rankByCourse(const std::string& classId, const std::string& courseId, bool desc = true) const;

    double gpa(const std::string& studentNo) const;
    double classAverageTotal(const std::string& classId) const;

private:
    static void assignRanks(std::vector<RankRow>& rows, bool desc);

    DataStore& m_store;
};
