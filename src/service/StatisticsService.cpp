#include "service/StatisticsService.h"

#include "common/StringUtil.h"

#include <algorithm>
#include <cmath>

namespace {

double round2(double value)
{
    return std::round(value * 100.0) / 100.0;
}

}  // namespace

StatisticsService::StatisticsService(DataStore& store) : m_store(store)
{
}

CourseStat StatisticsService::courseStat(const std::string& classId, const std::string& courseId) const
{
    CourseStat stat;
    stat.courseId = courseId;
    stat.courseName = m_store.courseNameOf(courseId);

    for (const auto& student : m_store.studentsOfClass(classId)) {
        for (const auto& score : m_store.scores()) {
            if (score.studentNo() != student->studentNo || score.courseId() != courseId) continue;
            ++stat.count;
            stat.sum += score.value();
            if (stat.count == 1) {
                stat.maximum = stat.minimum = score.value();
            } else {
                stat.maximum = std::max(stat.maximum, score.value());
                stat.minimum = std::min(stat.minimum, score.value());
            }
            if (score.value() >= 60.0) ++stat.passCount;
            else ++stat.failCount;
        }
    }

    if (stat.count > 0) {
        stat.average = stat.sum / stat.count;
        stat.passRate = 100.0 * stat.passCount / stat.count;
    }
    return stat;
}

std::vector<CourseStat> StatisticsService::classStats(const std::string& classId) const
{
    std::vector<CourseStat> result;
    for (const auto& course : m_store.courses()) {
        result.push_back(courseStat(classId, course.id));
    }
    return result;
}

void StatisticsService::assignRanks(std::vector<RankRow>& rows, bool desc)
{
    std::stable_sort(rows.begin(), rows.end(), [desc](const RankRow& a, const RankRow& b) {
        return desc ? a.total > b.total : a.total < b.total;
    });

    int rank = 1;
    for (size_t i = 0; i < rows.size(); ++i) {
        if (i > 0 && round2(rows[i].total) != round2(rows[i - 1].total)) {
            rank = (int)i + 1;
        }
        rows[i].rank = rank;
    }
}

std::vector<RankRow> StatisticsService::rankByTotal(const std::string& classId, bool desc) const
{
    std::vector<RankRow> rows;
    for (const auto& student : m_store.studentsOfClass(classId)) {
        RankRow row;
        row.studentNo = student->studentNo;
        row.name = student->name;

        int count = 0;
        for (const auto& score : m_store.scores()) {
            if (score.studentNo() != student->studentNo) continue;
            row.total += score.value();
            ++count;
        }
        row.average = count ? row.total / count : 0.0;
        rows.push_back(row);
    }

    assignRanks(rows, desc);
    return rows;
}

std::vector<RankRow> StatisticsService::rankByCourse(const std::string& classId,
                                                     const std::string& courseId,
                                                     bool desc) const
{
    std::vector<RankRow> rows;
    for (const auto& student : m_store.studentsOfClass(classId)) {
        for (const auto& score : m_store.scores()) {
            if (score.studentNo() != student->studentNo || score.courseId() != courseId) continue;
            RankRow row;
            row.studentNo = student->studentNo;
            row.name = student->name;
            row.total = score.value();
            row.average = score.value();
            rows.push_back(row);
        }
    }

    assignRanks(rows, desc);
    return rows;
}

double StatisticsService::gpa(const std::string& studentNo) const
{
    double creditSum = 0.0;
    double pointSum = 0.0;

    for (const auto& score : m_store.scores()) {
        if (score.studentNo() != studentNo) continue;
        const CourseRecord* course = m_store.findCourse(score.courseId());
        if (!course) continue;

        const double point = std::max(0.0, score.value() / 10.0 - 5.0);
        creditSum += course->credit;
        pointSum += point * course->credit;
    }

    return creditSum > 0.0 ? pointSum / creditSum : 0.0;
}

double StatisticsService::classAverageTotal(const std::string& classId) const
{
    auto rows = rankByTotal(classId, true);
    if (rows.empty()) return 0.0;

    double sum = 0.0;
    for (const auto& row : rows) sum += row.total;
    return sum / rows.size();
}
