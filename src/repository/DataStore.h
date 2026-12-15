#pragma once

#include "model/Entities.h"
#include "model/Score.h"

#include <filesystem>
#include <string>
#include <vector>

// 数据仓储：负责把六张"表"读进内存、再整体写回文本文件。
// 对外只暴露类型化的集合，界面上层不关心文件格式。
class DataStore
{
public:
    explicit DataStore(std::filesystem::path projectRoot = ".");

    void ensureLoaded();
    void reload();
    void saveAll();

    std::vector<Account>& accounts() { return m_accounts; }
    std::vector<StudentRecord>& students() { return m_students; }
    std::vector<TeacherRecord>& teachers() { return m_teachers; }
    std::vector<ClassRecord>& classes() { return m_classes; }
    std::vector<CourseRecord>& courses() { return m_courses; }
    std::vector<Score>& scores() { return m_scores; }

    const std::vector<Account>& accounts() const { return m_accounts; }
    const std::vector<StudentRecord>& students() const { return m_students; }
    const std::vector<TeacherRecord>& teachers() const { return m_teachers; }
    const std::vector<ClassRecord>& classes() const { return m_classes; }
    const std::vector<CourseRecord>& courses() const { return m_courses; }
    const std::vector<Score>& scores() const { return m_scores; }

    Account* findAccount(const std::string& account);
    StudentRecord* findStudent(const std::string& studentNo);
    StudentRecord* findStudentByAccount(const std::string& account);
    TeacherRecord* findTeacherByAccount(const std::string& account);
    ClassRecord* findClass(const std::string& classId);
    CourseRecord* findCourse(const std::string& courseId);

    const StudentRecord* findStudent(const std::string& studentNo) const;
    const ClassRecord* findClass(const std::string& classId) const;
    const CourseRecord* findCourse(const std::string& courseId) const;

    std::vector<const StudentRecord*> studentsOfClass(const std::string& classId) const;
    std::string classNameOf(const std::string& classId) const;
    std::string courseNameOf(const std::string& courseId) const;
    std::string nextStudentNo() const;

    const std::filesystem::path& root() const { return m_root; }
    std::filesystem::path dataDir() const { return m_root / "data"; }
    std::filesystem::path logDir() const { return m_root / "logs"; }
    std::filesystem::path backupDir() const { return m_root / "backup"; }
    std::filesystem::path exportDir() const { return m_root / "exports"; }

    void saveAccounts();
    void saveStudents();
    void saveTeachers();
    void saveScores();

private:
    void seedDefaults();
    void loadAll();

    std::vector<std::vector<std::string>> readRows(const std::filesystem::path& path) const;
    void writeRows(const std::filesystem::path& path,
                   const std::vector<std::vector<std::string>>& rows) const;

    std::filesystem::path m_root;
    bool m_loaded = false;

    std::vector<Account> m_accounts;
    std::vector<StudentRecord> m_students;
    std::vector<TeacherRecord> m_teachers;
    std::vector<ClassRecord> m_classes;
    std::vector<CourseRecord> m_courses;
    std::vector<Score> m_scores;
};
