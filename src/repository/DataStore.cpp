#include "repository/DataStore.h"

#include "common/Crypto.h"
#include "common/Exceptions.h"
#include "common/StringUtil.h"

#include <algorithm>
#include <fstream>
#include <random>
#include <set>

namespace fs = std::filesystem;

namespace {

const char* kVersionLine = "#VERSION,1";

std::string boolText(bool value)
{
    return value ? "1" : "0";
}

bool textBool(const std::string& text)
{
    return text == "1" || util::iequals(text, "true");
}

}  // namespace

DataStore::DataStore(fs::path projectRoot) : m_root(std::move(projectRoot))
{
}

void DataStore::ensureLoaded()
{
    if (m_loaded) return;

    std::error_code ec;
    fs::create_directories(dataDir(), ec);
    fs::create_directories(logDir(), ec);
    fs::create_directories(backupDir(), ec);
    fs::create_directories(exportDir(), ec);

    if (!fs::exists(dataDir() / "accounts.csv")) {
        seedDefaults();
    }
    loadAll();
    m_loaded = true;
}

void DataStore::reload()
{
    m_accounts.clear();
    m_students.clear();
    m_teachers.clear();
    m_classes.clear();
    m_courses.clear();
    m_scores.clear();
    loadAll();
}

std::vector<std::vector<std::string>> DataStore::readRows(const fs::path& path) const
{
    std::vector<std::vector<std::string>> rows;
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw DataFileException(path.string(), "文件不存在或无法打开");
    }

    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        try {
            rows.push_back(util::csvSplit(line));
        } catch (const std::exception& e) {
            throw DataFileException(path.string(), "第 " + std::to_string(lineNo) + " 行解析失败：" + e.what());
        }
    }
    return rows;
}

void DataStore::writeRows(const fs::path& path, const std::vector<std::vector<std::string>>& rows) const
{
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);

    const fs::path temp = path.string() + ".tmp";
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        if (!out) throw DataFileException(temp.string(), "无法创建临时文件");

        out << kVersionLine << "\n";
        for (const auto& row : rows) {
            std::string line;
            for (size_t i = 0; i < row.size(); ++i) {
                if (i) line += ",";
                line += util::csvEscape(row[i]);
            }
            out << line << "\n";
        }
        out.flush();
        if (!out) throw DataFileException(temp.string(), "写入失败");
    }

    std::error_code renameEc;
    fs::rename(temp, path, renameEc);
    if (renameEc) {
        fs::remove(path, ec);
        fs::rename(temp, path, renameEc);
        if (renameEc) {
            throw DataFileException(path.string(), "保存失败：" + renameEc.message());
        }
    }
}

void DataStore::seedDefaults()
{
    // 班级
    m_classes = {
        {"C01", "计科2301", "2023", "T1001"},
        {"C02", "计科2302", "2023", "T1001"},
        {"C03", "软件2301", "2023", "T1002"},
    };

    // 课程
    m_courses = {
        {"K01", "高等数学", 4.0},
        {"K02", "大学英语", 3.0},
        {"K03", "程序设计", 4.0},
        {"K04", "数据结构", 3.0},
        {"K05", "计算机组成", 3.0},
        {"K06", "体育", 2.0},
    };

    // 教师
    m_teachers = {
        {"T1001", "T1001", "李老师", {"C01", "C02"}},
        {"T1002", "T1002", "王老师", {"C03"}},
    };

    // 学生：全部虚构，学号 2023001 起，手机号 13800000001 起
    const std::vector<std::string> names = {
        "张三", "李四", "王五", "赵六", "陈晨", "刘洋",
        "杨帆", "黄敏", "周杰", "吴倩", "徐强", "孙丽",
        "马超", "朱婷", "胡军", "郭雪", "何平", "高翔",
    };

    m_students.clear();
    for (size_t i = 0; i < names.size(); ++i) {
        const int index = (int)i + 1;
        const std::string studentNo = "2023" + std::string(index < 10 ? "00" : "0") + std::to_string(index);
        std::string classId = index <= 6 ? "C01" : (index <= 12 ? "C02" : "C03");
        std::string phone = "138000000" + std::string(index < 10 ? "0" : "") + std::to_string(index);
        m_students.push_back({studentNo, studentNo, names[i], (index % 2) ? "男" : "女", "2023", classId, phone});
    }

    // 成绩：固定种子，保证每次初始化结果一致
    m_scores.clear();
    std::mt19937 rng(2026);
    std::uniform_int_distribution<int> dist(55, 100);
    for (const auto& student : m_students) {
        for (const auto& course : m_courses) {
            m_scores.emplace_back(student.studentNo, course.id, (double)dist(rng));
        }
    }

    // 账号：默认口令 123456，管理员 admin123
    m_accounts.clear();
    auto addAccount = [this](const std::string& account, const std::string& role, const std::string& password) {
        const std::string salt = util::randomHex(8);
        m_accounts.push_back({account, role, salt, util::hashPassword(salt, password), true});
    };
    addAccount("admin", "admin", "admin123");
    addAccount("T1001", "teacher", "123456");
    addAccount("T1002", "teacher", "123456");
    for (const auto& student : m_students) {
        addAccount(student.studentNo, "student", "123456");
    }

    saveAll();
}

void DataStore::loadAll()
{
    m_accounts.clear();
    m_students.clear();
    m_teachers.clear();
    m_classes.clear();
    m_courses.clear();
    m_scores.clear();

    for (const auto& row : readRows(dataDir() / "classes.csv")) {
        if (row.size() < 4) continue;
        m_classes.push_back({row[0], row[1], row[2], row[3]});
    }

    for (const auto& row : readRows(dataDir() / "courses.csv")) {
        if (row.size() < 3) continue;
        double credit = 0.0;
        util::tryParseDouble(row[2], credit);
        m_courses.push_back({row[0], row[1], credit});
    }

    for (const auto& row : readRows(dataDir() / "teachers.csv")) {
        if (row.size() < 4) continue;
        TeacherRecord teacher;
        teacher.teacherNo = row[0];
        teacher.account = row[1];
        teacher.name = row[2];
        teacher.classIds = util::split(row[3], ';');
        m_teachers.push_back(teacher);
    }

    for (const auto& row : readRows(dataDir() / "students.csv")) {
        if (row.size() < 7) continue;
        m_students.push_back({row[0], row[1], row[2], row[3], row[4], row[5], row[6]});
    }

    for (const auto& row : readRows(dataDir() / "accounts.csv")) {
        if (row.size() < 5) continue;
        m_accounts.push_back({row[0], row[1], row[2], row[3], textBool(row[4])});
    }

    for (const auto& row : readRows(dataDir() / "scores.csv")) {
        if (row.size() < 3) continue;
        double value = 0.0;
        if (!util::tryParseDouble(row[2], value)) continue;
        try {
            m_scores.emplace_back(row[0], row[1], value);
        } catch (const InvalidScoreException&) {
            // 跳过损坏的成绩行，避免整份数据无法加载
        }
    }
}

void DataStore::saveAll()
{
    saveStudents();
    saveTeachers();
    saveAccounts();
    saveScores();

    std::vector<std::vector<std::string>> classRows;
    for (const auto& c : m_classes) classRows.push_back({c.id, c.name, c.grade, c.headTeacherNo});
    writeRows(dataDir() / "classes.csv", classRows);

    std::vector<std::vector<std::string>> courseRows;
    for (const auto& c : m_courses) courseRows.push_back({c.id, c.name, util::formatDouble(c.credit, 1)});
    writeRows(dataDir() / "courses.csv", courseRows);
}

void DataStore::saveAccounts()
{
    std::vector<std::vector<std::string>> rows;
    for (const auto& a : m_accounts) {
        rows.push_back({a.account, a.role, a.salt, a.hash, boolText(a.enabled)});
    }
    writeRows(dataDir() / "accounts.csv", rows);
}

void DataStore::saveStudents()
{
    std::vector<std::vector<std::string>> rows;
    for (const auto& s : m_students) {
        rows.push_back({s.studentNo, s.account, s.name, s.gender, s.grade, s.classId, s.phone});
    }
    writeRows(dataDir() / "students.csv", rows);
}

void DataStore::saveTeachers()
{
    std::vector<std::vector<std::string>> rows;
    for (const auto& t : m_teachers) {
        rows.push_back({t.teacherNo, t.account, t.name, util::join(t.classIds, ";")});
    }
    writeRows(dataDir() / "teachers.csv", rows);
}

void DataStore::saveScores()
{
    std::vector<std::vector<std::string>> rows;
    for (const auto& s : m_scores) {
        rows.push_back({s.studentNo(), s.courseId(), util::formatDouble(s.value(), 1)});
    }
    writeRows(dataDir() / "scores.csv", rows);
}

Account* DataStore::findAccount(const std::string& account)
{
    auto it = std::find_if(m_accounts.begin(), m_accounts.end(),
                           [&](const Account& a) { return a.account == account; });
    return it == m_accounts.end() ? nullptr : &*it;
}

StudentRecord* DataStore::findStudent(const std::string& studentNo)
{
    auto it = std::find_if(m_students.begin(), m_students.end(),
                           [&](const StudentRecord& s) { return s.studentNo == studentNo; });
    return it == m_students.end() ? nullptr : &*it;
}

StudentRecord* DataStore::findStudentByAccount(const std::string& account)
{
    auto it = std::find_if(m_students.begin(), m_students.end(),
                           [&](const StudentRecord& s) { return s.account == account; });
    return it == m_students.end() ? nullptr : &*it;
}

TeacherRecord* DataStore::findTeacherByAccount(const std::string& account)
{
    auto it = std::find_if(m_teachers.begin(), m_teachers.end(),
                           [&](const TeacherRecord& t) { return t.account == account; });
    return it == m_teachers.end() ? nullptr : &*it;
}

ClassRecord* DataStore::findClass(const std::string& classId)
{
    auto it = std::find_if(m_classes.begin(), m_classes.end(),
                           [&](const ClassRecord& c) { return c.id == classId; });
    return it == m_classes.end() ? nullptr : &*it;
}

CourseRecord* DataStore::findCourse(const std::string& courseId)
{
    auto it = std::find_if(m_courses.begin(), m_courses.end(),
                           [&](const CourseRecord& c) { return c.id == courseId; });
    return it == m_courses.end() ? nullptr : &*it;
}

const StudentRecord* DataStore::findStudent(const std::string& studentNo) const
{
    auto it = std::find_if(m_students.begin(), m_students.end(),
                           [&](const StudentRecord& s) { return s.studentNo == studentNo; });
    return it == m_students.end() ? nullptr : &*it;
}

const ClassRecord* DataStore::findClass(const std::string& classId) const
{
    auto it = std::find_if(m_classes.begin(), m_classes.end(),
                           [&](const ClassRecord& c) { return c.id == classId; });
    return it == m_classes.end() ? nullptr : &*it;
}

const CourseRecord* DataStore::findCourse(const std::string& courseId) const
{
    auto it = std::find_if(m_courses.begin(), m_courses.end(),
                           [&](const CourseRecord& c) { return c.id == courseId; });
    return it == m_courses.end() ? nullptr : &*it;
}

std::vector<const StudentRecord*> DataStore::studentsOfClass(const std::string& classId) const
{
    std::vector<const StudentRecord*> result;
    for (const auto& s : m_students) {
        if (s.classId == classId) result.push_back(&s);
    }
    return result;
}

std::string DataStore::classNameOf(const std::string& classId) const
{
    const ClassRecord* c = findClass(classId);
    return c ? c->name : classId;
}

std::string DataStore::courseNameOf(const std::string& courseId) const
{
    const CourseRecord* c = findCourse(courseId);
    return c ? c->name : courseId;
}

std::string DataStore::nextStudentNo() const
{
    int maxNo = 2023000;
    for (const auto& s : m_students) {
        int value = 0;
        if (util::tryParseInt(s.studentNo, value) && value > maxNo) maxNo = value;
    }
    return std::to_string(maxNo + 1);
}
