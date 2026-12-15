#include "service/ImportExportService.h"

#include "common/Crypto.h"
#include "common/Exceptions.h"
#include "common/StringUtil.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <set>
#include <sstream>

namespace fs = std::filesystem;

namespace {

void writeTextFile(const fs::path& path, const std::string& content)
{
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) throw DataFileException(path.string(), "无法创建文件");
    out << content;
    if (!out) throw DataFileException(path.string(), "写入失败");
}

std::string scoreText(double value)
{
    return util::formatDouble(value, 1);
}

struct Band
{
    const char* label;
    const char* color;
    double low;
    double high;
    int count;
};

}  // namespace

ImportExportService::ImportExportService(DataStore& store,
                                         LogService& log,
                                         GradeService& grades,
                                         StatisticsService& stats)
    : m_store(store), m_log(log), m_grades(grades), m_stats(stats)
{
}

std::string ImportExportService::outPath(const std::string& prefix, const std::string& suffix) const
{
    std::error_code ec;
    fs::create_directories(m_store.exportDir(), ec);
    return (m_store.exportDir() / (prefix + "_" + util::timestampForFile() + "." + suffix)).string();
}

ImportReport ImportExportService::importScores(const User& actor, const std::string& filePath)
{
    if (!actor.can(Permission::EditScore)) {
        throw PermissionDeniedException(actor.account(), "批量导入成绩");
    }

    std::ifstream in(filePath, std::ios::binary);
    if (!in) throw DataFileException(filePath, "文件不存在或无法打开");

    ImportReport report;
    std::set<std::string> seen;
    std::string line;
    int lineNo = 0;

    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const std::string trimmed = util::trim(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        std::vector<std::string> fields;
        if (trimmed.find(',') != std::string::npos) {
            fields = util::csvSplit(trimmed);
        } else {
            std::istringstream iss(trimmed);
            std::string token;
            while (iss >> token) fields.push_back(token);
        }

        if (fields.size() < 3) {
            ++report.failed;
            report.errors.push_back("第 " + std::to_string(lineNo) + " 行：字段不足（应为 学号,课程号,成绩）");
            continue;
        }

        const std::string studentNo = util::trim(fields[0]);
        const std::string courseId = util::trim(fields[1]);
        double value = 0.0;

        if (!util::tryParseDouble(fields[2], value)) {
            ++report.failed;
            report.errors.push_back("第 " + std::to_string(lineNo) + " 行：成绩不是数字");
            continue;
        }

        const std::string key = studentNo + "|" + courseId;
        if (seen.count(key)) {
            ++report.failed;
            report.errors.push_back("第 " + std::to_string(lineNo) + " 行：同一学生同一课程重复出现");
            continue;
        }

        try {
            // 批量导入先逐行校验并写入内存，全部结束后统一落盘，避免每行都写文件
            m_grades.upsert(actor, studentNo, courseId, value, false);
            seen.insert(key);
            ++report.success;
        } catch (const AppException& e) {
            ++report.failed;
            report.errors.push_back("第 " + std::to_string(lineNo) + " 行：" + e.what());
        }
    }

    if (report.success > 0) {
        m_store.saveScores();
    }

    m_log.write(actor.account(), actor.role(), "IMPORT", filePath, "OK",
                "批量导入成功 " + std::to_string(report.success) + " 条，失败 " + std::to_string(report.failed) + " 条");
    return report;
}

ImportReport ImportExportService::importStudents(const User& actor, const std::string& filePath)
{
    if (!actor.can(Permission::ManageAccount)) {
        throw PermissionDeniedException(actor.account(), "批量导入学生");
    }

    std::ifstream in(filePath, std::ios::binary);
    if (!in) throw DataFileException(filePath, "文件不存在或无法打开");

    ImportReport report;
    std::string line;
    int lineNo = 0;

    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const std::string trimmed = util::trim(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        std::vector<std::string> fields;
        if (trimmed.find(',') != std::string::npos) {
            fields = util::csvSplit(trimmed);
        } else {
            std::istringstream iss(trimmed);
            std::string token;
            while (iss >> token) fields.push_back(token);
        }

        if (fields.size() < 4) {
            ++report.failed;
            report.errors.push_back("第 " + std::to_string(lineNo) + " 行：字段不足（学号,姓名,性别,班级编号,电话）");
            continue;
        }

        const std::string studentNo = util::trim(fields[0]);
        const std::string name = util::trim(fields[1]);
        const std::string gender = util::trim(fields[2]);
        const std::string classId = util::trim(fields[3]);
        const std::string phone = fields.size() >= 5 ? util::trim(fields[4]) : "";

        if (studentNo.empty() || name.empty()) {
            ++report.failed;
            report.errors.push_back("第 " + std::to_string(lineNo) + " 行：学号或姓名为空");
            continue;
        }
        if (m_store.findStudent(studentNo) || m_store.findAccount(studentNo)) {
            ++report.failed;
            report.errors.push_back("第 " + std::to_string(lineNo) + " 行：学号 " + studentNo + " 已存在");
            continue;
        }
        const ClassRecord* classRecord = m_store.findClass(classId);
        if (!classRecord) {
            ++report.failed;
            report.errors.push_back("第 " + std::to_string(lineNo) + " 行：班级 " + classId + " 不存在");
            continue;
        }

        std::string salt = util::randomHex(8);
        m_store.accounts().push_back({studentNo, "student", salt, util::hashPassword(salt, "123456"), true});
        m_store.students().push_back({studentNo, studentNo, name, gender, classRecord->grade, classId, phone});
        ++report.success;
    }

    if (report.success > 0) {
        m_store.saveAll();
    }

    m_log.write(actor.account(), actor.role(), "IMPORT_STUDENTS", filePath, "OK",
                "批量导入学生成功 " + std::to_string(report.success) + " 条，失败 " + std::to_string(report.failed) + " 条");
    return report;
}

std::string ImportExportService::exportStudentReport(const std::string& studentNo)
{
    const StudentRecord* student = m_store.findStudent(studentNo);
    if (!student) throw NotFoundException("学号 " + studentNo);

    std::ostringstream out;
    out << "学生成绩单\n";
    out << "生成时间：" << util::nowString() << "\n";
    out << "学号：" << student->studentNo << "  姓名：" << student->name << "  班级：" << m_store.classNameOf(student->classId)
        << "  联系电话：" << student->phone << "\n";
    out << "------------------------------------------------------------\n";
    out << "课程编号\t课程名称\t学分\t成绩\n";

    double total = 0.0;
    int count = 0;
    for (const auto& score : m_grades.ofStudent(studentNo)) {
        const CourseRecord* course = m_store.findCourse(score.courseId());
        out << score.courseId() << "\t" << (course ? course->name : "未知课程") << "\t"
            << (course ? util::formatDouble(course->credit, 1) : "-") << "\t" << scoreText(score.value()) << "\n";
        total += score.value();
        ++count;
    }

    out << "------------------------------------------------------------\n";
    out << "总分：" << scoreText(total) << "  平均分：" << util::formatDouble(count ? total / count : 0.0)
        << "  绩点：" << util::formatDouble(m_stats.gpa(studentNo)) << "\n";

    int rank = 0;
    for (const auto& row : m_stats.rankByTotal(student->classId, true)) {
        if (row.studentNo == studentNo) rank = row.rank;
    }
    out << "班级总分排名：" << rank << "\n";

    const std::string path = outPath(studentNo + "_report", "txt");
    writeTextFile(path, out.str());
    return path;
}

std::string ImportExportService::exportClassScores(const std::string& classId)
{
    std::ostringstream out;
    out << "班级成绩单\n";
    out << "班级：" << m_store.classNameOf(classId) << "  生成时间：" << util::nowString() << "\n";

    out << "学号\t姓名";
    for (const auto& course : m_store.courses()) out << "\t" << course.name;
    out << "\t总分\t平均分\n";

    for (const auto& student : m_store.studentsOfClass(classId)) {
        out << student->studentNo << "\t" << student->name;
        double total = 0.0;
        int count = 0;
        for (const auto& course : m_store.courses()) {
            bool found = false;
            const double value = m_grades.scoreOf(student->studentNo, course.id, found);
            out << "\t" << (found ? scoreText(value) : "-");
            if (found) {
                total += value;
                ++count;
            }
        }
        out << "\t" << scoreText(total) << "\t" << util::formatDouble(count ? total / count : 0.0) << "\n";
    }

    const std::string path = outPath(classId + "_scores", "txt");
    writeTextFile(path, out.str());
    return path;
}

std::string ImportExportService::exportRanking(const std::string& classId)
{
    std::ostringstream out;
    out << "班级排名表\n";
    out << "班级：" << m_store.classNameOf(classId) << "  生成时间：" << util::nowString() << "\n";
    out << "名次\t学号\t姓名\t总分\t平均分\n";

    for (const auto& row : m_stats.rankByTotal(classId, true)) {
        out << row.rank << "\t" << row.studentNo << "\t" << row.name << "\t" << scoreText(row.total) << "\t"
            << util::formatDouble(row.average) << "\n";
    }

    const std::string path = outPath(classId + "_ranking", "txt");
    writeTextFile(path, out.str());
    return path;
}

std::string ImportExportService::exportStats(const std::string& classId)
{
    std::ostringstream out;
    out << "班级统计报表\n";
    out << "班级：" << m_store.classNameOf(classId) << "  生成时间：" << util::nowString() << "\n";
    out << "课程\t平均分\t最高分\t最低分\t及格人数\t不及格人数\t及格率(%)\n";

    for (const auto& stat : m_stats.classStats(classId)) {
        out << stat.courseName << "\t" << util::formatDouble(stat.average) << "\t" << scoreText(stat.maximum) << "\t"
            << scoreText(stat.minimum) << "\t" << stat.passCount << "\t" << stat.failCount << "\t"
            << util::formatDouble(stat.passRate) << "\n";
    }

    out << "\n班级总分平均值：" << util::formatDouble(m_stats.classAverageTotal(classId)) << "\n";

    const std::string path = outPath(classId + "_stats", "txt");
    writeTextFile(path, out.str());
    return path;
}

std::string ImportExportService::exportClassHtml(const std::string& classId)
{
    std::vector<Band> bands = {
        {"90-100", "#2E75B6", 90.0, 100.0, 0},
        {"80-89", "#4EA3D9", 80.0, 89.99, 0},
        {"70-79", "#7FC0A8", 70.0, 79.99, 0},
        {"60-69", "#E8B45A", 60.0, 69.99, 0},
        {"<60", "#D9534F", 0.0, 59.99, 0},
    };

    int total = 0;
    for (const auto& score : m_grades.ofClass(classId)) {
        for (auto& band : bands) {
            if (score.value() >= band.low && score.value() <= band.high) {
                ++band.count;
                ++total;
                break;
            }
        }
    }

    std::ostringstream out;
    out << "<!DOCTYPE html>\n<html lang=\"zh-CN\">\n<head>\n<meta charset=\"utf-8\">\n";
    out << "<title>班级成绩图表 - " << m_store.classNameOf(classId) << "</title>\n";
    out << "<style>body{font-family:'Microsoft YaHei',sans-serif;margin:30px;color:#22303E}"
           "h1{font-size:22px}table{border-collapse:collapse;margin-top:16px}"
           "th,td{border:1px solid #bbb;padding:6px 12px;text-align:center}"
           "th{background:#E8EEF6}</style>\n</head>\n<body>\n";
    out << "<h1>" << m_store.classNameOf(classId) << " 成绩分布</h1>\n";
    out << "<p>生成时间：" << util::nowString() << "　样本数：" << total << "</p>\n";

    // 饼图
    const double cx = 160.0, cy = 160.0, r = 120.0;
    out << "<svg width=\"340\" height=\"340\" viewBox=\"0 0 340 340\">\n";
    double startAngle = -90.0;
    for (const auto& band : bands) {
        if (band.count == 0 || total == 0) continue;
        const double sweep = 360.0 * band.count / total;
        const double endAngle = startAngle + sweep;
        const double a1 = startAngle * 3.14159265358979323846 / 180.0;
        const double a2 = endAngle * 3.14159265358979323846 / 180.0;
        const double x1 = cx + r * std::cos(a1);
        const double y1 = cy + r * std::sin(a1);
        const double x2 = cx + r * std::cos(a2);
        const double y2 = cy + r * std::sin(a2);
        const int largeArc = sweep > 180.0 ? 1 : 0;

        out << "<path d=\"M " << cx << " " << cy << " L " << x1 << " " << y1 << " A " << r << " " << r
            << " 0 " << largeArc << " 1 " << x2 << " " << y2 << " Z\" fill=\"" << band.color
            << "\" stroke=\"white\" stroke-width=\"2\"/>\n";
        if (sweep > 20.0) {
            const double mid = (startAngle + endAngle) / 2.0 * 3.14159265358979323846 / 180.0;
            out << "<text x=\"" << cx + r * 0.62 * std::cos(mid) << "\" y=\"" << cy + r * 0.62 * std::sin(mid)
                << "\" fill=\"white\" font-size=\"13\" text-anchor=\"middle\">" << band.count << "</text>\n";
        }
        startAngle = endAngle;
    }
    out << "</svg>\n";

    // 柱状图
    int maxCount = 1;
    for (const auto& band : bands) maxCount = std::max(maxCount, band.count);
    out << "<svg width=\"440\" height=\"300\" viewBox=\"0 0 440 300\">\n";
    out << "<line x1=\"40\" y1=\"250\" x2=\"420\" y2=\"250\" stroke=\"#8899AA\"/>\n";
    for (size_t i = 0; i < bands.size(); ++i) {
        const int barHeight = (int)(180.0 * bands[i].count / maxCount);
        const int x = 55 + (int)i * 72;
        const int y = 250 - barHeight;
        out << "<rect x=\"" << x << "\" y=\"" << y << "\" width=\"46\" height=\"" << barHeight
            << "\" fill=\"" << bands[i].color << "\"/>\n";
        out << "<text x=\"" << x + 23 << "\" y=\"" << y - 6
            << "\" font-size=\"12\" text-anchor=\"middle\">" << bands[i].count << "</text>\n";
        out << "<text x=\"" << x + 23 << "\" y=\"270\" font-size=\"12\" text-anchor=\"middle\">" << bands[i].label
            << "</text>\n";
    }
    out << "</svg>\n";

    // 图例与统计表
    out << "<p>";
    for (const auto& band : bands) {
        out << "<span style=\"display:inline-block;width:12px;height:12px;background:" << band.color
            << ";margin:0 6px 0 14px\"></span>" << band.label << "（" << band.count << " 人）";
    }
    out << "</p>\n";

    out << "<table><tr><th>课程</th><th>平均分</th><th>最高分</th><th>最低分</th><th>及格率</th></tr>\n";
    for (const auto& stat : m_stats.classStats(classId)) {
        out << "<tr><td>" << stat.courseName << "</td><td>" << util::formatDouble(stat.average) << "</td><td>"
            << scoreText(stat.maximum) << "</td><td>" << scoreText(stat.minimum) << "</td><td>"
            << util::formatDouble(stat.passRate) << "%</td></tr>\n";
    }
    out << "</table>\n</body>\n</html>\n";

    const std::string path = outPath(classId + "_chart", "html");
    writeTextFile(path, out.str());
    return path;
}

std::string ImportExportService::exportLogs(const std::vector<std::string>& lines)
{
    std::ostringstream out;
    out << "操作日志导出\n生成时间：" << util::nowString() << "\n";
    out << "时间|账号|角色|动作|对象|结果|详情\n";
    for (const auto& line : lines) out << line << "\n";

    const std::string path = outPath("logs", "txt");
    writeTextFile(path, out.str());
    return path;
}


