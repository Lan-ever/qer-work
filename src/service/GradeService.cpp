#include "service/GradeService.h"

#include "common/Exceptions.h"
#include "common/StringUtil.h"

#include <algorithm>

GradeService::GradeService(DataStore& store, LogService& log) : m_store(store), m_log(log)
{
}

void GradeService::checkScope(const User& actor, const StudentRecord& student) const
{
    if (!actor.can(Permission::EditScore)) {
        throw PermissionDeniedException(actor.account(), "编辑成绩");
    }
    if (actor.role() == Role::Teacher) {
        const Teacher* teacher = dynamic_cast<const Teacher*>(&actor);
        if (!teacher || !teacher->teaches(student.classId)) {
            throw PermissionDeniedException(actor.account(), "操作非所辖班级 " + student.classId + " 的成绩");
        }
    }
}

void GradeService::upsert(const User& actor,
                          const std::string& studentNo,
                          const std::string& courseId,
                          double value,
                          bool persist)
{
    StudentRecord* student = m_store.findStudent(studentNo);
    if (!student) throw NotFoundException("学号 " + studentNo);
    checkScope(actor, *student);

    if (!m_store.findCourse(courseId)) {
        throw NotFoundException("课程 " + courseId);
    }

    // Score 构造时完成 0 至 100 校验
    Score incoming(studentNo, courseId, value);

    auto& scores = m_store.scores();
    auto it = std::find_if(scores.begin(), scores.end(), [&](const Score& s) {
        return s.studentNo() == studentNo && s.courseId() == courseId;
    });

    std::string detail;
    if (it == scores.end()) {
        scores.push_back(incoming);
        detail = "新增成绩 " + util::formatDouble(value, 1);
    } else {
        detail = "修改成绩 " + util::formatDouble(it->value(), 1) + " -> " + util::formatDouble(value, 1);
        it->setValue(value);
    }

    if (persist) {
        m_store.saveScores();
        m_log.write(actor.account(), actor.role(), "UPDATE_SCORE", studentNo + "/" + courseId, "OK", detail);
    }
}

void GradeService::remove(const User& actor, const std::string& studentNo, const std::string& courseId)
{
    StudentRecord* student = m_store.findStudent(studentNo);
    if (!student) throw NotFoundException("学号 " + studentNo);
    checkScope(actor, *student);

    auto& scores = m_store.scores();
    auto it = std::find_if(scores.begin(), scores.end(), [&](const Score& s) {
        return s.studentNo() == studentNo && s.courseId() == courseId;
    });
    if (it == scores.end()) throw NotFoundException("该学生该课程的成绩");

    scores.erase(it);
    m_store.saveScores();
    m_log.write(actor.account(), actor.role(), "DELETE_SCORE", studentNo + "/" + courseId, "OK", "删除成绩");
}

std::vector<Score> GradeService::ofStudent(const std::string& studentNo) const
{
    std::vector<Score> result;
    for (const auto& s : m_store.scores()) {
        if (s.studentNo() == studentNo) result.push_back(s);
    }
    return result;
}

std::vector<Score> GradeService::ofClass(const std::string& classId) const
{
    std::vector<Score> result;
    for (const auto& s : m_store.scores()) {
        const StudentRecord* student = m_store.findStudent(s.studentNo());
        if (student && student->classId == classId) result.push_back(s);
    }
    return result;
}

double GradeService::total(const std::string& studentNo) const
{
    double sum = 0.0;
    for (const auto& s : m_store.scores()) {
        if (s.studentNo() == studentNo) sum += s.value();
    }
    return sum;
}

int GradeService::count(const std::string& studentNo) const
{
    int n = 0;
    for (const auto& s : m_store.scores()) {
        if (s.studentNo() == studentNo) ++n;
    }
    return n;
}

double GradeService::average(const std::string& studentNo) const
{
    const int n = count(studentNo);
    return n == 0 ? 0.0 : total(studentNo) / n;
}

double GradeService::scoreOf(const std::string& studentNo, const std::string& courseId, bool& found) const
{
    for (const auto& s : m_store.scores()) {
        if (s.studentNo() == studentNo && s.courseId() == courseId) {
            found = true;
            return s.value();
        }
    }
    found = false;
    return 0.0;
}
