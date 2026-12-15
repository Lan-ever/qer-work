#pragma once

#include "model/User.h"
#include "repository/DataStore.h"
#include "service/GradeService.h"
#include "service/LogService.h"
#include "service/StatisticsService.h"

#include <string>
#include <vector>

struct ImportReport
{
    int success = 0;
    int failed = 0;
    std::vector<std::string> errors;
};

// 批量导入与报表导出：报表统一落在 exports/ 目录，文件名带时间戳。
class ImportExportService
{
public:
    ImportExportService(DataStore& store,
                        LogService& log,
                        GradeService& grades,
                        StatisticsService& stats);

    ImportReport importScores(const User& actor, const std::string& filePath);

    // 批量导入学生：每行 "学号,姓名,性别,班级编号,联系电话"
    ImportReport importStudents(const User& actor, const std::string& filePath);

    std::string exportStudentReport(const std::string& studentNo);
    std::string exportClassScores(const std::string& classId);
    std::string exportRanking(const std::string& classId);
    std::string exportStats(const std::string& classId);
    std::string exportClassHtml(const std::string& classId);
    std::string exportLogs(const std::vector<std::string>& lines);

private:
    std::string outPath(const std::string& prefix, const std::string& suffix) const;

    DataStore& m_store;
    LogService& m_log;
    GradeService& m_grades;
    StatisticsService& m_stats;
};
