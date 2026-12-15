#include "ui/TeacherPage.h"

#include "common/Exceptions.h"
#include "common/StringUtil.h"
#include "ui/ChartDialog.h"
#include "ui/QtUtil.h"

#include <QComboBox>
#include <QDebug>
#include <fstream>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QTableWidgetItem>
#include <QVBoxLayout>

TeacherPage::TeacherPage(DataStore& store,
                         GradeService& grades,
                         StatisticsService& stats,
                         ImportExportService& io,
                         LogService& log,
                         const User& user,
                         QWidget* parent)
    : QTabWidget(parent),
      m_store(store),
      m_grades(grades),
      m_stats(stats),
      m_io(io),
      m_log(log),
      m_user(user)
{
    m_teacher = dynamic_cast<const Teacher*>(&m_user);

    buildStudents();
    buildScores();
    buildRanking();
    buildStats();

    reloadAll();
}

QString TeacherPage::currentClassId() const
{
    return m_classBox ? m_classBox->currentData().toString() : QString();
}

void TeacherPage::buildStudents()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* bar = new QHBoxLayout();
    m_classBox = new QComboBox(page);
    if (m_teacher) {
        for (const auto& classId : m_teacher->classIds()) {
            m_classBox->addItem(qs(m_store.classNameOf(classId)), qs(classId));
        }
    }
    auto* importButton = new QPushButton(QStringLiteral("批量导入"), page);
    auto* chartButton = new QPushButton(QStringLiteral("图表"), page);
    auto* exportButton = new QPushButton(QStringLiteral("导出"), page);
    auto* menu = new QMenu(exportButton);
    menu->addAction(QStringLiteral("班级成绩单"), this, &TeacherPage::exportScores);
    menu->addAction(QStringLiteral("排名表"), this, &TeacherPage::exportRanking);
    menu->addAction(QStringLiteral("统计报表"), this, &TeacherPage::exportStats);
    exportButton->setMenu(menu);

    m_search = new QLineEdit(page);
    m_search->setPlaceholderText(QStringLiteral("按姓名或学号检索"));
    auto* editButton = new QPushButton(QStringLiteral("修改联系电话"), page);

    bar->addWidget(new QLabel(QStringLiteral("班级："), page));
    bar->addWidget(m_classBox);
    bar->addWidget(importButton);
    bar->addWidget(chartButton);
    bar->addWidget(exportButton);
    bar->addSpacing(12);
    bar->addWidget(m_search, 1);
    bar->addWidget(editButton);
    layout->addLayout(bar);

    m_studentTable = makeTable({QStringLiteral("学号"), QStringLiteral("姓名"), QStringLiteral("性别"),
                                QStringLiteral("联系电话"), QStringLiteral("总分"), QStringLiteral("平均分")}, page);
    layout->addWidget(m_studentTable);

    addTab(page, QStringLiteral("学生名单"));

    connect(m_classBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { reloadAll(); });
    connect(importButton, &QPushButton::clicked, this, &TeacherPage::importScores);
    connect(chartButton, &QPushButton::clicked, this, &TeacherPage::showChart);
    connect(m_search, &QLineEdit::textChanged, this, [this](const QString&) { loadStudents(); });
    connect(editButton, &QPushButton::clicked, this, &TeacherPage::editPhone);
}

void TeacherPage::buildScores()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    m_scoreHint = new QLabel(QStringLiteral("直接双击“成绩”单元格即可录入或修改，成绩必须在 0 至 100 之间。"), page);
    m_scoreHint->setStyleSheet(QStringLiteral("color:#555;padding:4px;"));
    layout->addWidget(m_scoreHint);

    m_scoreTable = makeTable({QStringLiteral("学号"), QStringLiteral("姓名")}, page);
    m_scoreTable->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    layout->addWidget(m_scoreTable);

    addTab(page, QStringLiteral("成绩管理"));

    connect(m_scoreTable, &QTableWidget::itemChanged, this, &TeacherPage::onScoreChanged);
}

void TeacherPage::buildRanking()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* bar = new QHBoxLayout();
    m_rankType = new QComboBox(page);
    m_rankType->addItems({QStringLiteral("总分排名"), QStringLiteral("平均分排名"), QStringLiteral("单科排名")});
    m_rankCourse = new QComboBox(page);
    for (const auto& course : m_store.courses()) {
        m_rankCourse->addItem(qs(course.name), qs(course.id));
    }
    m_rankOrder = new QComboBox(page);
    m_rankOrder->addItems({QStringLiteral("降序（高分在前）"), QStringLiteral("升序（低分在前）")});
    auto* queryButton = new QPushButton(QStringLiteral("查询"), page);

    bar->addWidget(m_rankType);
    bar->addWidget(m_rankCourse);
    bar->addWidget(m_rankOrder);
    bar->addWidget(queryButton);
    bar->addStretch();
    layout->addLayout(bar);

    m_rankTable = makeTable({QStringLiteral("名次"), QStringLiteral("学号"), QStringLiteral("姓名"),
                             QStringLiteral("总分/成绩"), QStringLiteral("平均分")}, page);
    layout->addWidget(m_rankTable);
    addTab(page, QStringLiteral("排名"));

    connect(queryButton, &QPushButton::clicked, this, &TeacherPage::loadRanking);
    connect(m_rankType, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index) {
        m_rankCourse->setEnabled(index == 2);
        loadRanking();
    });
    connect(m_rankCourse, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { loadRanking(); });
    connect(m_rankOrder, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { loadRanking(); });
    m_rankCourse->setEnabled(false);
}

void TeacherPage::buildStats()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    m_statTable = makeTable({QStringLiteral("课程"), QStringLiteral("平均分"), QStringLiteral("最高分"),
                             QStringLiteral("最低分"), QStringLiteral("及格人数"),
                             QStringLiteral("不及格人数"), QStringLiteral("及格率")}, page);
    layout->addWidget(m_statTable);

    m_statSummary = new QLabel(page);
    m_statSummary->setStyleSheet(QStringLiteral("font-size:13px;color:#333;padding:6px;"));
    layout->addWidget(m_statSummary);

    addTab(page, QStringLiteral("班级统计"));
}

void TeacherPage::reloadAll()
{
    if (m_loading || currentClassId().isEmpty()) return;
    m_loading = true;
    loadStudents();
    loadScores();
    loadRanking();
    loadStats();
    m_loading = false;
}

void TeacherPage::loadStudents()
{
    if (!m_studentTable) return;
    m_studentTable->setRowCount(0);
    const QString keyword = m_search ? m_search->text().trimmed() : QString();

    for (const auto& student : m_store.studentsOfClass(ss(currentClassId()))) {
        if (!keyword.isEmpty() && !qs(student->name).contains(keyword) &&
            !qs(student->studentNo).contains(keyword)) {
            continue;
        }
        addRow(m_studentTable, {qs(student->studentNo), qs(student->name), qs(student->gender), qs(student->phone),
                                qs(util::formatDouble(m_grades.total(student->studentNo), 1)),
                                qs(util::formatDouble(m_grades.average(student->studentNo)))});
    }
}

void TeacherPage::loadScores()
{
    if (!m_scoreTable) return;

    const bool wasLoading = m_loading;
    m_loading = true;

    QStringList headers = {QStringLiteral("学号"), QStringLiteral("姓名")};
    m_courseIds.clear();
    for (const auto& course : m_store.courses()) {
        headers << qs(course.name);
        m_courseIds << qs(course.id);
    }
    m_scoreTable->setColumnCount(headers.size());
    m_scoreTable->setHorizontalHeaderLabels(headers);
    m_scoreTable->setRowCount(0);

    for (const auto& student : m_store.studentsOfClass(ss(currentClassId()))) {
        const int row = m_scoreTable->rowCount();
        m_scoreTable->insertRow(row);

        auto addCell = [&](int col, const QString& text, bool editable) {
            auto* item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            if (!editable) item->setFlags(item->flags() & ~Qt::ItemIsEditable);
            m_scoreTable->setItem(row, col, item);
        };

        addCell(0, qs(student->studentNo), false);
        addCell(1, qs(student->name), false);
        for (int i = 0; i < m_courseIds.size(); ++i) {
            bool found = false;
            const double value = m_grades.scoreOf(student->studentNo, ss(m_courseIds[i]), found);
            addCell(i + 2, found ? qs(util::formatDouble(value, 1)) : QString(), true);
        }
    }

    m_loading = wasLoading;
}

void TeacherPage::onScoreChanged(QTableWidgetItem* item)
{
    if (m_loading || !item || item->column() < 2) return;

    const int row = item->row();
    const int col = item->column();
    const int courseIndex = col - 2;
    if (courseIndex < 0 || courseIndex >= m_courseIds.size()) return;

    QTableWidgetItem* studentItem = m_scoreTable->item(row, 0);
    if (!studentItem) return;
    const std::string studentNo = ss(studentItem->text());
    const std::string courseId = ss(m_courseIds[courseIndex]);

    bool ok = false;
    const double value = item->text().toDouble(&ok);

    try {
        if (!ok) throw AppException("成绩必须是数字");
        m_grades.upsert(m_user, studentNo, courseId, value);
        m_scoreHint->setText(QStringLiteral("已保存：%1 的 %2 成绩为 %3")
                                 .arg(qs(studentNo))
                                 .arg(m_courseIds[courseIndex])
                                 .arg(qs(util::formatDouble(value, 1))));
    } catch (const std::exception& error) {
        QMessageBox::warning(this, QStringLiteral("成绩未保存"), QString::fromUtf8(error.what()));
        m_loading = true;
        bool found = false;
        const double oldValue = m_grades.scoreOf(studentNo, courseId, found);
        item->setText(found ? qs(util::formatDouble(oldValue, 1)) : QString());
        m_loading = false;
        m_scoreHint->setText(QStringLiteral("修改已撤销，请重新输入 0 至 100 的成绩。"));
    }
}

void TeacherPage::loadRanking()
{
    if (!m_rankTable || currentClassId().isEmpty()) return;

    const int type = m_rankType ? m_rankType->currentIndex() : 0;
    const bool desc = !m_rankOrder || m_rankOrder->currentIndex() == 0;
    m_rankTable->setRowCount(0);

    if (type == 2) {
        const std::string courseId = ss(m_rankCourse->currentData().toString());
        for (const auto& row : m_stats.rankByCourse(ss(currentClassId()), courseId, desc)) {
            addRow(m_rankTable, {QString::number(row.rank), qs(row.studentNo), qs(row.name),
                                 qs(util::formatDouble(row.total, 1)), QStringLiteral("—")});
        }
        return;
    }

    for (const auto& row : m_stats.rankByTotal(ss(currentClassId()), desc)) {
        addRow(m_rankTable, {QString::number(row.rank), qs(row.studentNo), qs(row.name),
                             qs(util::formatDouble(row.total, 1)), qs(util::formatDouble(row.average))});
    }
}

void TeacherPage::loadStats()
{
    if (!m_statTable || currentClassId().isEmpty()) return;
    m_statTable->setRowCount(0);

    for (const auto& stat : m_stats.classStats(ss(currentClassId()))) {
        addRow(m_statTable, {qs(stat.courseName), qs(util::formatDouble(stat.average)),
                             qs(util::formatDouble(stat.maximum, 1)), qs(util::formatDouble(stat.minimum, 1)),
                             QString::number(stat.passCount), QString::number(stat.failCount),
                             qs(util::formatDouble(stat.passRate)) + QStringLiteral("%")});
    }

    m_statSummary->setText(QStringLiteral("班级总分平均值：%1")
                               .arg(qs(util::formatDouble(m_stats.classAverageTotal(ss(currentClassId()))))));
}

void TeacherPage::editPhone()
{
    const int row = m_studentTable->currentRow();
    if (row < 0) {
        showInfo(this, QStringLiteral("请先在表格中选择一名学生"));
        return;
    }

    const std::string studentNo = ss(m_studentTable->item(row, 0)->text());
    StudentRecord* student = m_store.findStudent(studentNo);
    if (!student) return;

    bool ok = false;
    const QString phone = QInputDialog::getText(this, QStringLiteral("修改联系电话"),
                                                QStringLiteral("%1 的新电话：").arg(qs(student->name)),
                                                QLineEdit::Normal, qs(student->phone), &ok);
    if (!ok || phone.trimmed().isEmpty()) return;

    student->phone = ss(phone.trimmed());
    m_store.saveStudents();
    m_log.write(m_user.account(), m_user.role(), "UPDATE_STUDENT", studentNo, "OK", "修改联系电话");
    loadStudents();
    showInfo(this, QStringLiteral("联系电话已保存"));
}

void TeacherPage::exportScores()
{
    try {
        const std::string path = m_io.exportClassScores(ss(currentClassId()));
        m_log.write(m_user.account(), m_user.role(), "EXPORT", "班级成绩单", "OK", path);
        showInfo(this, QStringLiteral("已导出：\n%1").arg(QFileInfo(qs(path)).absoluteFilePath()));
    } catch (const std::exception& error) {
        showError(this, error);
    }
}

void TeacherPage::exportRanking()
{
    try {
        const std::string path = m_io.exportRanking(ss(currentClassId()));
        m_log.write(m_user.account(), m_user.role(), "EXPORT", "排名表", "OK", path);
        showInfo(this, QStringLiteral("已导出：\n%1").arg(QFileInfo(qs(path)).absoluteFilePath()));
    } catch (const std::exception& error) {
        showError(this, error);
    }
}

void TeacherPage::exportStats()
{
    try {
        const std::string path = m_io.exportStats(ss(currentClassId()));
        m_log.write(m_user.account(), m_user.role(), "EXPORT", "统计报表", "OK", path);
        showInfo(this, QStringLiteral("已导出：\n%1").arg(QFileInfo(qs(path)).absoluteFilePath()));
    } catch (const std::exception& error) {
        showError(this, error);
    }
}

void TeacherPage::showChart()
{
    try {
        const std::string path = m_io.exportClassHtml(ss(currentClassId()));
        m_log.write(m_user.account(), m_user.role(), "EXPORT", "成绩图表", "OK", path);

        ChartDialog dialog(m_store, m_stats, ss(currentClassId()), this);
        dialog.exec();

        openLocalFile(path);
    } catch (const std::exception& error) {
        showError(this, error);
    }
}

void TeacherPage::importScores()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("选择要导入的成绩文件"),
                                                      QString(), QStringLiteral("文本文件 (*.txt *.csv);;所有文件 (*)"));
    if (path.isEmpty()) return;

    try {
        const ImportReport report = m_io.importScores(m_user, ss(path));
        QString message = QStringLiteral("导入完成：成功 %1 条，失败 %2 条。")
                              .arg(report.success)
                              .arg(report.failed);
        const int show = qMin(10, static_cast<int>(report.errors.size()));
        for (int i = 0; i < show; ++i) {
            message += QStringLiteral("\n") + qs(report.errors[i]);
        }
        if (static_cast<int>(report.errors.size()) > show) {
            message += QStringLiteral("\n……其余 %1 条略").arg(report.errors.size() - show);
        }

        QMessageBox box(QMessageBox::Information, QStringLiteral("批量导入"), message, QMessageBox::Ok, this);
        box.exec();

        reloadAll();
    } catch (const std::exception& error) {
        showError(this, error);
    }
}






