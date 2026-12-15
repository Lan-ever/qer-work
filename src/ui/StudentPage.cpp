#include "ui/StudentPage.h"

#include "common/StringUtil.h"
#include "ui/QtUtil.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

StudentPage::StudentPage(DataStore& store,
                         AuthService& auth,
                         GradeService& grades,
                         StatisticsService& stats,
                         ImportExportService& io,
                         LogService& log,
                         const User& user,
                         QWidget* parent)
    : QTabWidget(parent),
      m_store(store),
      m_auth(auth),
      m_grades(grades),
      m_stats(stats),
      m_io(io),
      m_log(log),
      m_user(user)
{
    m_student = dynamic_cast<const Student*>(&m_user);

    buildProfile();
    buildScores();
    buildStats();
    buildLoginRecords();
}

void StudentPage::buildProfile()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* title = new QLabel(QStringLiteral("个人信息（只读）"), page);
    title->setStyleSheet(QStringLiteral("font-size:15px;font-weight:bold;color:#1F3864;"));
    layout->addWidget(title);

    auto* form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignRight);
    if (m_student) {
        form->addRow(QStringLiteral("学号"), new QLabel(qs(m_student->studentNo()), page));
        form->addRow(QStringLiteral("姓名"), new QLabel(qs(m_student->name()), page));
        form->addRow(QStringLiteral("性别"), new QLabel(qs(m_student->gender()), page));
        form->addRow(QStringLiteral("年级"), new QLabel(qs(m_student->grade()), page));
        form->addRow(QStringLiteral("班级"), new QLabel(qs(m_store.classNameOf(m_student->classId())), page));
        form->addRow(QStringLiteral("联系电话"), new QLabel(qs(m_student->phone()), page));
    }
    layout->addLayout(form);

    auto* passwordButton = new QPushButton(QStringLiteral("修改登录密码"), page);
    connect(passwordButton, &QPushButton::clicked, this, &StudentPage::changePassword);
    layout->addWidget(passwordButton, 0, Qt::AlignLeft);

    layout->addStretch();

    addTab(page, QStringLiteral("个人信息"));
}

void StudentPage::buildScores()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    m_scoreTable = makeTable({QStringLiteral("课程编号"), QStringLiteral("课程名称"),
                              QStringLiteral("学分"), QStringLiteral("成绩")}, page);
    layout->addWidget(m_scoreTable);

    m_summary = new QLabel(page);
    m_summary->setStyleSheet(QStringLiteral("font-size:13px;color:#333;padding:6px;"));
    layout->addWidget(m_summary);

    auto* exportButton = new QPushButton(QStringLiteral("导出我的成绩单"), page);
    connect(exportButton, &QPushButton::clicked, this, &StudentPage::exportReport);
    layout->addWidget(exportButton, 0, Qt::AlignLeft);

    addTab(page, QStringLiteral("我的成绩"));

    if (!m_student) return;
    for (const auto& score : m_grades.ofStudent(m_student->studentNo())) {
        const CourseRecord* course = m_store.findCourse(score.courseId());
        addRow(m_scoreTable, {qs(score.courseId()), course ? qs(course->name) : QStringLiteral("未知"),
                              course ? qs(util::formatDouble(course->credit, 1)) : QStringLiteral("-"),
                              qs(util::formatDouble(score.value(), 1))});
    }

    const int count = m_grades.count(m_student->studentNo());
    m_summary->setText(QStringLiteral("总分：%1　平均分：%2　已录入科目：%3")
                           .arg(qs(util::formatDouble(m_grades.total(m_student->studentNo()), 1)))
                           .arg(qs(util::formatDouble(m_grades.average(m_student->studentNo()))))
                           .arg(count));
}

void StudentPage::buildStats()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    m_statSummary = new QLabel(page);
    m_statSummary->setStyleSheet(QStringLiteral("font-size:13px;color:#333;padding:4px;"));
    layout->addWidget(m_statSummary);

    m_statTable = makeTable({QStringLiteral("课程"), QStringLiteral("我的成绩"),
                             QStringLiteral("班级排名"), QStringLiteral("班级平均分")}, page);
    layout->addWidget(m_statTable);

    addTab(page, QStringLiteral("学业统计"));

    if (!m_student) return;

    int totalRank = 0;
    int classSize = 0;
    for (const auto& row : m_stats.rankByTotal(m_student->classId(), true)) {
        ++classSize;
        if (row.studentNo == m_student->studentNo()) totalRank = row.rank;
    }

    m_statSummary->setText(QStringLiteral("绩点（学分加权）：%1　　班级总分排名：%2 / %3")
                               .arg(qs(util::formatDouble(m_stats.gpa(m_student->studentNo()))))
                               .arg(totalRank)
                               .arg(classSize));

    for (const auto& course : m_store.courses()) {
        bool found = false;
        const double myScore = m_grades.scoreOf(m_student->studentNo(), course.id, found);
        if (!found) continue;

        int rank = 0;
        for (const auto& row : m_stats.rankByCourse(m_student->classId(), course.id, true)) {
            if (row.studentNo == m_student->studentNo()) rank = row.rank;
        }
        const CourseStat stat = m_stats.courseStat(m_student->classId(), course.id);
        addRow(m_statTable, {qs(course.name), qs(util::formatDouble(myScore, 1)), QString::number(rank),
                             qs(util::formatDouble(stat.average))});
    }
}

void StudentPage::exportReport()
{
    if (!m_student) return;
    try {
        const std::string path = m_io.exportStudentReport(m_student->studentNo());
        m_log.write(m_user.account(), m_user.role(), "EXPORT", "个人成绩单", "OK", path);
        showInfo(this, QStringLiteral("成绩单已导出：\n%1").arg(QFileInfo(qs(path)).absoluteFilePath()));
    } catch (const std::exception& error) {
        showError(this, error);
    }
}

void StudentPage::changePassword()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("修改登录密码"));

    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout();
    auto* oldEdit = new QLineEdit(&dialog);
    auto* newEdit = new QLineEdit(&dialog);
    auto* confirmEdit = new QLineEdit(&dialog);
    oldEdit->setEchoMode(QLineEdit::Password);
    newEdit->setEchoMode(QLineEdit::Password);
    confirmEdit->setEchoMode(QLineEdit::Password);
    form->addRow(QStringLiteral("原密码"), oldEdit);
    form->addRow(QStringLiteral("新密码（至少 6 位）"), newEdit);
    form->addRow(QStringLiteral("确认新密码"), confirmEdit);
    layout->addLayout(form);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) return;

    if (newEdit->text() != confirmEdit->text()) {
        showInfo(this, QStringLiteral("两次输入的新密码不一致"));
        return;
    }

    try {
        m_auth.changePassword(m_user, ss(oldEdit->text()), ss(newEdit->text()));
        showInfo(this, QStringLiteral("密码修改成功"));
    } catch (const std::exception& error) {
        showError(this, error);
    }
}
void StudentPage::buildLoginRecords()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* hint = new QLabel(QStringLiteral("最近 50 条与本人账号相关的操作记录（登录、改密、导出等）"), page);
    hint->setStyleSheet(QStringLiteral("color:#555;padding:4px;"));
    layout->addWidget(hint);

    m_recordTable = makeTable({QStringLiteral("时间"), QStringLiteral("动作"),
                               QStringLiteral("对象"), QStringLiteral("结果"), QStringLiteral("详情")}, page);
    layout->addWidget(m_recordTable);
    addTab(page, QStringLiteral("登录记录"));

    for (const auto& line : m_log.forAccount(m_user.account(), 50)) {
        const std::vector<std::string> fields = util::split(line, '|', true);
        if (fields.size() < 7) continue;
        addRow(m_recordTable, {qs(fields[0]), qs(fields[3]), qs(fields[4]), qs(fields[5]), qs(fields[6])});
    }
}
