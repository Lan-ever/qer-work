#include "ui/AdminPage.h"

#include "common/Crypto.h"
#include "common/Exceptions.h"
#include "common/StringUtil.h"
#include "ui/QtUtil.h"

#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace {

std::string displayNameOf(DataStore& store, const Account& account)
{
    if (account.role == "student") {
        const StudentRecord* student = store.findStudentByAccount(account.account);
        return student ? student->name : "（档案缺失）";
    }
    if (account.role == "teacher") {
        const TeacherRecord* teacher = store.findTeacherByAccount(account.account);
        return teacher ? teacher->name : "（档案缺失）";
    }
    return "系统管理员";
}

QString roleText(const std::string& role)
{
    if (role == "student") return QStringLiteral("学生");
    if (role == "teacher") return QStringLiteral("教师");
    return QStringLiteral("管理员");
}

}  // namespace

AdminPage::AdminPage(DataStore& store,
                     LogService& log,
                     BackupService& backup,
                     GradeService& grades,
                     ImportExportService& io,
                     const User& user,
                     QWidget* parent)
    : QTabWidget(parent),
      m_store(store),
      m_log(log),
      m_backup(backup),
      m_grades(grades),
      m_io(io),
      m_user(user)
{
    buildAccounts();
    buildStudents();
    buildCatalog();
    buildScores();
    buildLogs();
    buildBackup();

    reloadAccounts();
    reloadStudents();
    reloadCatalog();
    reloadLogs();
    reloadBackups();
}

void AdminPage::buildAccounts()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* bar = new QHBoxLayout();
    auto* addStudent = new QPushButton(QStringLiteral("新增学生账号"), page);
    auto* importStudent = new QPushButton(QStringLiteral("批量导入学生"), page);
    auto* addTeacher = new QPushButton(QStringLiteral("新增教师账号"), page);
    auto* removeButton = new QPushButton(QStringLiteral("删除账号"), page);
    auto* toggleButton = new QPushButton(QStringLiteral("禁用/启用"), page);
    auto* resetButton = new QPushButton(QStringLiteral("重置密码"), page);
    auto* refreshButton = new QPushButton(QStringLiteral("刷新"), page);
    bar->addWidget(addStudent);
    bar->addWidget(importStudent);
    bar->addWidget(addTeacher);
    bar->addWidget(removeButton);
    bar->addWidget(toggleButton);
    bar->addWidget(resetButton);
    bar->addWidget(refreshButton);
    bar->addStretch();
    layout->addLayout(bar);

    m_accountTable = makeTable({QStringLiteral("账号"), QStringLiteral("角色"), QStringLiteral("姓名"),
                                QStringLiteral("状态")}, page);
    layout->addWidget(m_accountTable);
    addTab(page, QStringLiteral("账号管理"));

    connect(addStudent, &QPushButton::clicked, this, &AdminPage::addStudentAccount);
    connect(importStudent, &QPushButton::clicked, this, &AdminPage::importStudents);
    connect(addTeacher, &QPushButton::clicked, this, &AdminPage::addTeacherAccount);
    connect(removeButton, &QPushButton::clicked, this, &AdminPage::deleteAccount);
    connect(toggleButton, &QPushButton::clicked, this, &AdminPage::toggleAccount);
    connect(resetButton, &QPushButton::clicked, this, &AdminPage::resetPassword);
    connect(refreshButton, &QPushButton::clicked, this, &AdminPage::reloadAccounts);
}

void AdminPage::buildStudents()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* bar = new QHBoxLayout();
    m_studentClass = new QComboBox(page);
    for (const auto& item : m_store.classes()) {
        m_studentClass->addItem(qs(item.name), qs(item.id));
    }
    auto* editButton = new QPushButton(QStringLiteral("修改信息"), page);
    auto* removeButton = new QPushButton(QStringLiteral("删除学生"), page);
    auto* refreshButton = new QPushButton(QStringLiteral("刷新"), page);
    bar->addWidget(new QLabel(QStringLiteral("班级："), page));
    bar->addWidget(m_studentClass);
    bar->addWidget(editButton);
    bar->addWidget(removeButton);
    bar->addWidget(refreshButton);
    bar->addStretch();
    layout->addLayout(bar);

    m_studentTable = makeTable({QStringLiteral("学号"), QStringLiteral("姓名"), QStringLiteral("性别"),
                                QStringLiteral("联系电话"), QStringLiteral("总分")}, page);
    layout->addWidget(m_studentTable);
    addTab(page, QStringLiteral("学生管理"));

    connect(m_studentClass, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
        reloadStudents();
    });
    connect(editButton, &QPushButton::clicked, this, &AdminPage::editStudent);
    connect(removeButton, &QPushButton::clicked, this, &AdminPage::deleteStudent);
    connect(refreshButton, &QPushButton::clicked, this, &AdminPage::reloadStudents);
}

void AdminPage::buildCatalog()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* classBar = new QHBoxLayout();
    auto* addClassButton = new QPushButton(QStringLiteral("新增班级"), page);
    auto* refreshClassButton = new QPushButton(QStringLiteral("刷新"), page);
    classBar->addWidget(new QLabel(QStringLiteral("班级列表"), page));
    classBar->addStretch();
    classBar->addWidget(addClassButton);
    classBar->addWidget(refreshClassButton);
    layout->addLayout(classBar);

    m_classTable = makeTable({QStringLiteral("编号"), QStringLiteral("班级名称"), QStringLiteral("年级"),
                              QStringLiteral("班主任"), QStringLiteral("人数")}, page);
    layout->addWidget(m_classTable);

    auto* courseBar = new QHBoxLayout();
    auto* addCourseButton = new QPushButton(QStringLiteral("新增课程"), page);
    courseBar->addWidget(new QLabel(QStringLiteral("课程列表"), page));
    courseBar->addStretch();
    courseBar->addWidget(addCourseButton);
    layout->addLayout(courseBar);

    m_courseTable = makeTable({QStringLiteral("编号"), QStringLiteral("课程名称"), QStringLiteral("学分")}, page);
    layout->addWidget(m_courseTable);

    addTab(page, QStringLiteral("班级与课程"));

    connect(addClassButton, &QPushButton::clicked, this, &AdminPage::addClass);
    connect(refreshClassButton, &QPushButton::clicked, this, &AdminPage::reloadCatalog);
    connect(addCourseButton, &QPushButton::clicked, this, &AdminPage::addCourse);
}

void AdminPage::buildLogs()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* bar = new QHBoxLayout();
    m_logSearch = new QLineEdit(page);
    m_logSearch->setPlaceholderText(QStringLiteral("输入关键字（账号、动作、学号等）"));
    auto* searchButton = new QPushButton(QStringLiteral("搜索"), page);
    auto* refreshButton = new QPushButton(QStringLiteral("刷新"), page);
    auto* exportButton = new QPushButton(QStringLiteral("导出日志"), page);
    auto* clearButton = new QPushButton(QStringLiteral("清空日志"), page);
    bar->addWidget(m_logSearch);
    bar->addWidget(searchButton);
    bar->addWidget(refreshButton);
    bar->addWidget(exportButton);
    bar->addWidget(clearButton);
    layout->addLayout(bar);

    m_logTable = makeTable({QStringLiteral("时间"), QStringLiteral("账号"), QStringLiteral("角色"),
                            QStringLiteral("动作"), QStringLiteral("对象"), QStringLiteral("结果"),
                            QStringLiteral("详情")}, page);
    layout->addWidget(m_logTable);
    addTab(page, QStringLiteral("操作日志"));

    connect(searchButton, &QPushButton::clicked, this, &AdminPage::searchLogs);
    connect(refreshButton, &QPushButton::clicked, this, &AdminPage::reloadLogs);
    connect(exportButton, &QPushButton::clicked, this, &AdminPage::exportLogs);
    connect(clearButton, &QPushButton::clicked, this, &AdminPage::clearLogs);
}

void AdminPage::buildBackup()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* bar = new QHBoxLayout();
    auto* createButton = new QPushButton(QStringLiteral("创建备份"), page);
    auto* restoreButton = new QPushButton(QStringLiteral("从选中备份恢复"), page);
    auto* refreshButton = new QPushButton(QStringLiteral("刷新"), page);
    bar->addWidget(createButton);
    bar->addWidget(restoreButton);
    bar->addWidget(refreshButton);
    bar->addStretch();
    layout->addLayout(bar);

    m_backupList = new QListWidget(page);
    layout->addWidget(m_backupList);
    addTab(page, QStringLiteral("备份与恢复"));

    connect(createButton, &QPushButton::clicked, this, &AdminPage::createBackup);
    connect(restoreButton, &QPushButton::clicked, this, &AdminPage::restoreBackup);
    connect(refreshButton, &QPushButton::clicked, this, &AdminPage::reloadBackups);
}

void AdminPage::reloadAccounts()
{
    m_accountTable->setRowCount(0);
    for (const auto& account : m_store.accounts()) {
        addRow(m_accountTable, {qs(account.account), roleText(account.role), qs(displayNameOf(m_store, account)),
                                account.enabled ? QStringLiteral("正常") : QStringLiteral("已禁用")});
    }
}

void AdminPage::reloadStudents()
{
    m_studentTable->setRowCount(0);
    const std::string classId = ss(m_studentClass->currentData().toString());
    for (const auto& student : m_store.studentsOfClass(classId)) {
        addRow(m_studentTable, {qs(student->studentNo), qs(student->name), qs(student->gender), qs(student->phone),
                                qs(util::formatDouble(m_grades.total(student->studentNo), 1))});
    }
}

void AdminPage::reloadCatalog()
{
    m_classTable->setRowCount(0);
    for (const auto& item : m_store.classes()) {
        addRow(m_classTable, {qs(item.id), qs(item.name), qs(item.grade), qs(item.headTeacherNo),
                              QString::number(m_store.studentsOfClass(item.id).size())});
    }

    m_courseTable->setRowCount(0);
    for (const auto& course : m_store.courses()) {
        addRow(m_courseTable, {qs(course.id), qs(course.name), qs(util::formatDouble(course.credit, 1))});
    }
}

void AdminPage::reloadLogs()
{
    m_logTable->setRowCount(0);
    for (const auto& line : m_log.recent(100)) {
        const std::vector<std::string> fields = util::split(line, '|', true);
        QStringList values;
        for (const auto& field : fields) values << qs(field);
        while (values.size() < 7) values << QString();
        addRow(m_logTable, values.mid(0, 7));
    }
}

void AdminPage::reloadBackups()
{
    m_backupList->clear();
    for (const auto& name : m_backup.listBackups()) {
        m_backupList->addItem(qs(name));
    }
}

void AdminPage::addStudentAccount()
{
    if (m_store.classes().empty()) {
        showInfo(this, QStringLiteral("请先创建班级"));
        return;
    }

    QStringList classNames;
    for (const auto& item : m_store.classes()) classNames << qs(item.name + "（" + item.id + "）");

    bool ok = false;
    const QString classText = QInputDialog::getItem(this, QStringLiteral("新增学生账号"),
                                                    QStringLiteral("班级："), classNames, 0, false, &ok);
    if (!ok) return;

    const int classIndex = classNames.indexOf(classText);
    const std::string classId = m_store.classes()[static_cast<size_t>(classIndex)].id;

    const QString defaultNo = qs(m_store.nextStudentNo());
    const QString studentNo = QInputDialog::getText(this, QStringLiteral("新增学生账号"), QStringLiteral("学号："),
                                                    QLineEdit::Normal, defaultNo, &ok);
    if (!ok || studentNo.trimmed().isEmpty()) return;
    if (m_store.findStudent(ss(studentNo)) || m_store.findAccount(ss(studentNo))) {
        showInfo(this, QStringLiteral("该学号已存在"));
        return;
    }

    const QString name = QInputDialog::getText(this, QStringLiteral("新增学生账号"), QStringLiteral("姓名："),
                                               QLineEdit::Normal, QString(), &ok);
    if (!ok || name.trimmed().isEmpty()) return;

    const QStringList genders = {QStringLiteral("男"), QStringLiteral("女")};
    const QString gender = QInputDialog::getItem(this, QStringLiteral("新增学生账号"), QStringLiteral("性别："),
                                                 genders, 0, false, &ok);
    if (!ok) return;

    const QString phone = QInputDialog::getText(this, QStringLiteral("新增学生账号"), QStringLiteral("联系电话："),
                                                QLineEdit::Normal, QString(), &ok);
    if (!ok) return;

    const std::string no = ss(studentNo.trimmed());
    std::string salt = util::randomHex(8);
    m_store.accounts().push_back({no, "student", salt, util::hashPassword(salt, "123456"), true});
    m_store.students().push_back({no, no, ss(name.trimmed()), ss(gender), "2023", classId, ss(phone.trimmed())});
    m_store.saveAll();
    m_log.write(m_user.account(), m_user.role(), "ADD_ACCOUNT", no, "OK", "新增学生账号");
    reloadAccounts();
    reloadStudents();
    showInfo(this, QStringLiteral("学生账号已创建，初始密码 123456"));
}

void AdminPage::addTeacherAccount()
{
    bool ok = false;
    const QString teacherNo = QInputDialog::getText(this, QStringLiteral("新增教师账号"),
                                                    QStringLiteral("教师工号（如 T1003）："),
                                                    QLineEdit::Normal, QString(), &ok);
    if (!ok || teacherNo.trimmed().isEmpty()) return;
    if (m_store.findAccount(ss(teacherNo))) {
        showInfo(this, QStringLiteral("账号已存在"));
        return;
    }

    const QString name = QInputDialog::getText(this, QStringLiteral("新增教师账号"), QStringLiteral("姓名："),
                                               QLineEdit::Normal, QString(), &ok);
    if (!ok || name.trimmed().isEmpty()) return;

    QString classListText;
    for (const auto& item : m_store.classes()) classListText += qs(item.id) + " ";
    const QString classIds = QInputDialog::getText(this, QStringLiteral("新增教师账号"),
                                                   QStringLiteral("负责班级编号（多个用逗号分隔）：\n可选：") + classListText,
                                                   QLineEdit::Normal, QString(), &ok);
    if (!ok) return;

    std::vector<std::string> ids;
    for (const auto& part : util::split(ss(classIds), ',')) {
        const std::string trimmed = util::trim(part);
        if (!trimmed.empty()) ids.push_back(trimmed);
    }

    const std::string no = ss(teacherNo.trimmed());
    std::string salt = util::randomHex(8);
    m_store.accounts().push_back({no, "teacher", salt, util::hashPassword(salt, "123456"), true});
    m_store.teachers().push_back({no, no, ss(name.trimmed()), ids});
    m_store.saveAll();
    m_log.write(m_user.account(), m_user.role(), "ADD_ACCOUNT", no, "OK", "新增教师账号");
    reloadAccounts();
    showInfo(this, QStringLiteral("教师账号已创建，初始密码 123456"));
}

void AdminPage::deleteAccount()
{
    const int row = m_accountTable->currentRow();
    if (row < 0) {
        showInfo(this, QStringLiteral("请先选择账号"));
        return;
    }

    const std::string account = ss(m_accountTable->item(row, 0)->text());
    if (account == m_user.account()) {
        showInfo(this, QStringLiteral("不能删除当前登录账号"));
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("删除账号"),
                              QStringLiteral("确定删除账号 %1 及其档案和成绩吗？").arg(qs(account)))
        != QMessageBox::Yes) {
        return;
    }

    auto& accounts = m_store.accounts();
    accounts.erase(std::remove_if(accounts.begin(), accounts.end(),
                                  [&](const Account& item) { return item.account == account; }),
                   accounts.end());

    StudentRecord* student = m_store.findStudentByAccount(account);
    if (student) {
        const std::string studentNo = student->studentNo;
        auto& students = m_store.students();
        students.erase(std::remove_if(students.begin(), students.end(),
                                      [&](const StudentRecord& item) { return item.studentNo == studentNo; }),
                       students.end());
        auto& scores = m_store.scores();
        scores.erase(std::remove_if(scores.begin(), scores.end(),
                                    [&](const Score& item) { return item.studentNo() == studentNo; }),
                     scores.end());
    }

    auto& teachers = m_store.teachers();
    teachers.erase(std::remove_if(teachers.begin(), teachers.end(),
                                  [&](const TeacherRecord& item) { return item.account == account; }),
                   teachers.end());

    m_store.saveAll();
    m_log.write(m_user.account(), m_user.role(), "DELETE_ACCOUNT", account, "OK", "删除账号");
    reloadAccounts();
    reloadStudents();
    showInfo(this, QStringLiteral("账号已删除"));
}

void AdminPage::toggleAccount()
{
    const int row = m_accountTable->currentRow();
    if (row < 0) {
        showInfo(this, QStringLiteral("请先选择账号"));
        return;
    }

    const std::string account = ss(m_accountTable->item(row, 0)->text());
    if (account == m_user.account()) {
        showInfo(this, QStringLiteral("不能禁用当前登录账号"));
        return;
    }

    Account* record = m_store.findAccount(account);
    if (!record) return;
    record->enabled = !record->enabled;
    m_store.saveAccounts();
    m_log.write(m_user.account(), m_user.role(), "TOGGLE_ACCOUNT", account, "OK",
                record->enabled ? "启用账号" : "禁用账号");
    reloadAccounts();
}

void AdminPage::resetPassword()
{
    const int row = m_accountTable->currentRow();
    if (row < 0) {
        showInfo(this, QStringLiteral("请先选择账号"));
        return;
    }

    const std::string account = ss(m_accountTable->item(row, 0)->text());
    Account* record = m_store.findAccount(account);
    if (!record) return;

    std::string salt = util::randomHex(8);
    record->salt = salt;
    record->hash = util::hashPassword(salt, "123456");
    m_store.saveAccounts();
    m_log.write(m_user.account(), m_user.role(), "RESET_PASSWORD", account, "OK", "重置为初始密码");
    showInfo(this, QStringLiteral("密码已重置为 123456"));
}

void AdminPage::editStudent()
{
    const int row = m_studentTable->currentRow();
    if (row < 0) {
        showInfo(this, QStringLiteral("请先选择学生"));
        return;
    }

    const std::string studentNo = ss(m_studentTable->item(row, 0)->text());
    StudentRecord* student = m_store.findStudent(studentNo);
    if (!student) return;

    bool ok = false;
    const QString phone = QInputDialog::getText(this, QStringLiteral("修改学生信息"),
                                                QStringLiteral("%1 的新电话（留空不修改）：").arg(qs(student->name)),
                                                QLineEdit::Normal, qs(student->phone), &ok);
    if (!ok) return;
    if (!phone.trimmed().isEmpty()) student->phone = ss(phone.trimmed());

    QStringList classNames;
    for (const auto& item : m_store.classes()) classNames << qs(item.name + "（" + item.id + "）");
    const QString classText = QInputDialog::getItem(this, QStringLiteral("修改学生信息"),
                                                    QStringLiteral("班级："), classNames,
                                                    classNames.indexOf(qs(m_store.classNameOf(student->classId)) +
                                                                       "（" + qs(student->classId) + "）"),
                                                    false, &ok);
    if (ok && !classText.isEmpty()) {
        const int index = classNames.indexOf(classText);
        if (index >= 0) student->classId = m_store.classes()[static_cast<size_t>(index)].id;
    }

    m_store.saveStudents();
    m_log.write(m_user.account(), m_user.role(), "UPDATE_STUDENT", studentNo, "OK", "管理员修改学生信息");
    reloadStudents();
    showInfo(this, QStringLiteral("学生信息已保存"));
}

void AdminPage::deleteStudent()
{
    const int row = m_studentTable->currentRow();
    if (row < 0) {
        showInfo(this, QStringLiteral("请先选择学生"));
        return;
    }

    const std::string studentNo = ss(m_studentTable->item(row, 0)->text());
    StudentRecord* student = m_store.findStudent(studentNo);
    if (!student) return;
    if (QMessageBox::question(this, QStringLiteral("删除学生"),
                              QStringLiteral("确定删除 %1（%2）及其账号和成绩吗？")
                                  .arg(qs(student->name), qs(studentNo)))
        != QMessageBox::Yes) {
        return;
    }

    const std::string account = student->account;
    auto& students = m_store.students();
    students.erase(std::remove_if(students.begin(), students.end(),
                                  [&](const StudentRecord& item) { return item.studentNo == studentNo; }),
                   students.end());
    auto& scores = m_store.scores();
    scores.erase(std::remove_if(scores.begin(), scores.end(),
                                [&](const Score& item) { return item.studentNo() == studentNo; }),
                 scores.end());
    auto& accounts = m_store.accounts();
    accounts.erase(std::remove_if(accounts.begin(), accounts.end(),
                                  [&](const Account& item) { return item.account == account; }),
                   accounts.end());

    m_store.saveAll();
    m_log.write(m_user.account(), m_user.role(), "DELETE_STUDENT", studentNo, "OK", "删除学生");
    reloadStudents();
    reloadAccounts();
    showInfo(this, QStringLiteral("学生已删除"));
}

void AdminPage::addClass()
{
    bool ok = false;
    const QString id = QInputDialog::getText(this, QStringLiteral("新增班级"), QStringLiteral("班级编号（如 C04）："),
                                             QLineEdit::Normal, QString(), &ok);
    if (!ok || id.trimmed().isEmpty()) return;
    if (m_store.findClass(ss(id))) {
        showInfo(this, QStringLiteral("班级编号已存在"));
        return;
    }

    const QString name = QInputDialog::getText(this, QStringLiteral("新增班级"), QStringLiteral("班级名称："),
                                               QLineEdit::Normal, QString(), &ok);
    if (!ok || name.trimmed().isEmpty()) return;
    const QString grade = QInputDialog::getText(this, QStringLiteral("新增班级"), QStringLiteral("年级："),
                                                QLineEdit::Normal, QStringLiteral("2023"), &ok);
    if (!ok) return;
    const QString teacher = QInputDialog::getText(this, QStringLiteral("新增班级"),
                                                  QStringLiteral("班主任工号（可留空）："),
                                                  QLineEdit::Normal, QString(), &ok);
    if (!ok) return;

    m_store.classes().push_back({ss(id.trimmed()), ss(name.trimmed()), ss(grade.trimmed()), ss(teacher.trimmed())});
    m_store.saveAll();
    m_log.write(m_user.account(), m_user.role(), "ADD_CLASS", ss(id), "OK", "新增班级");
    reloadCatalog();

    m_studentClass->clear();
    for (const auto& item : m_store.classes()) m_studentClass->addItem(qs(item.name), qs(item.id));
    showInfo(this, QStringLiteral("班级已新增"));
}

void AdminPage::addCourse()
{
    bool ok = false;
    const QString id = QInputDialog::getText(this, QStringLiteral("新增课程"), QStringLiteral("课程编号（如 K07）："),
                                             QLineEdit::Normal, QString(), &ok);
    if (!ok || id.trimmed().isEmpty()) return;
    if (m_store.findCourse(ss(id))) {
        showInfo(this, QStringLiteral("课程编号已存在"));
        return;
    }

    const QString name = QInputDialog::getText(this, QStringLiteral("新增课程"), QStringLiteral("课程名称："),
                                               QLineEdit::Normal, QString(), &ok);
    if (!ok || name.trimmed().isEmpty()) return;

    const double credit = QInputDialog::getDouble(this, QStringLiteral("新增课程"), QStringLiteral("学分："),
                                                  3.0, 0.5, 10.0, 1, &ok);
    if (!ok) return;

    m_store.courses().push_back({ss(id.trimmed()), ss(name.trimmed()), credit});
    m_store.saveAll();
    m_log.write(m_user.account(), m_user.role(), "ADD_COURSE", ss(id), "OK", "新增课程");
    reloadCatalog();
    showInfo(this, QStringLiteral("课程已新增"));
}

void AdminPage::searchLogs()
{
    const QString keyword = m_logSearch->text().trimmed();
    m_logTable->setRowCount(0);
    const auto lines = keyword.isEmpty() ? m_log.recent(100) : m_log.search(ss(keyword), 100);
    for (const auto& line : lines) {
        const std::vector<std::string> fields = util::split(line, '|', true);
        QStringList values;
        for (const auto& field : fields) values << qs(field);
        while (values.size() < 7) values << QString();
        addRow(m_logTable, values.mid(0, 7));
    }
}

void AdminPage::exportLogs()
{
    try {
        const std::string path = m_io.exportLogs(m_log.recent(100000));
        m_log.write(m_user.account(), m_user.role(), "EXPORT", "操作日志", "OK", path);
        showInfo(this, QStringLiteral("日志已导出：\n%1").arg(QFileInfo(qs(path)).absoluteFilePath()));
    } catch (const std::exception& error) {
        showError(this, error);
    }
}

void AdminPage::clearLogs()
{
    if (QMessageBox::question(this, QStringLiteral("清空日志"), QStringLiteral("确定清空所有操作日志吗？"))
        != QMessageBox::Yes) {
        return;
    }
    m_log.clear();
    m_log.write(m_user.account(), m_user.role(), "CLEAR_LOG", "全部日志", "OK", "清空日志");
    reloadLogs();
    showInfo(this, QStringLiteral("日志已清空"));
}

void AdminPage::createBackup()
{
    try {
        const std::string name = m_backup.createBackup();
        m_log.write(m_user.account(), m_user.role(), "BACKUP", name, "OK", "创建数据备份");
        reloadBackups();
        showInfo(this, QStringLiteral("备份已创建：%1").arg(qs(name)));
    } catch (const std::exception& error) {
        showError(this, error);
    }
}

void AdminPage::restoreBackup()
{
    QListWidgetItem* item = m_backupList->currentItem();
    if (!item) {
        showInfo(this, QStringLiteral("请先选择一个备份"));
        return;
    }

    const std::string name = ss(item->text());
    if (QMessageBox::question(this, QStringLiteral("恢复备份"),
                              QStringLiteral("恢复会覆盖当前数据，确定继续吗？"))
        != QMessageBox::Yes) {
        return;
    }

    try {
        m_backup.restore(name);
        m_log.write(m_user.account(), m_user.role(), "RESTORE", name, "OK", "恢复数据备份");
        reloadAccounts();
        reloadStudents();
        reloadCatalog();
        reloadLogs();
        showInfo(this, QStringLiteral("数据已恢复"));
    } catch (const std::exception& error) {
        showError(this, error);
    }
}
void AdminPage::buildScores()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);

    auto* bar = new QHBoxLayout();
    m_scoreClass = new QComboBox(page);
    for (const auto& item : m_store.classes()) {
        m_scoreClass->addItem(qs(item.name), qs(item.id));
    }
    auto* hint = new QLabel(QStringLiteral("管理员可维护任意班级成绩；双击成绩单元格修改，范围 0 至 100。"), page);
    hint->setStyleSheet(QStringLiteral("color:#555;padding:4px;"));
    auto* importScoresButton = new QPushButton(QStringLiteral("批量导入成绩"), page);
    bar->addWidget(new QLabel(QStringLiteral("班级："), page));
    bar->addWidget(m_scoreClass);
    bar->addSpacing(12);
    bar->addWidget(importScoresButton);
    bar->addSpacing(12);
    bar->addWidget(hint, 1);
    layout->addLayout(bar);

    m_scoreTable = makeTable({QStringLiteral("学号"), QStringLiteral("姓名")}, page);
    m_scoreTable->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    layout->addWidget(m_scoreTable);
    addTab(page, QStringLiteral("成绩维护"));

    connect(m_scoreClass, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { reloadScores(); });
    connect(m_scoreTable, &QTableWidget::itemChanged, this, &AdminPage::onScoreChanged);
    connect(importScoresButton, &QPushButton::clicked, this, &AdminPage::importScores);
    reloadScores();
}

void AdminPage::reloadScores()
{
    if (!m_scoreTable) return;

    m_scoreLoading = true;

    QStringList headers = {QStringLiteral("学号"), QStringLiteral("姓名")};
    m_courseIds.clear();
    for (const auto& course : m_store.courses()) {
        headers << qs(course.name);
        m_courseIds << qs(course.id);
    }
    m_scoreTable->setColumnCount(headers.size());
    m_scoreTable->setHorizontalHeaderLabels(headers);
    m_scoreTable->setRowCount(0);

    const std::string classId = ss(m_scoreClass->currentData().toString());
    for (const auto& student : m_store.studentsOfClass(classId)) {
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

    m_scoreLoading = false;
}

void AdminPage::onScoreChanged(QTableWidgetItem* item)
{
    if (m_scoreLoading || !item || item->column() < 2) return;

    const int row = item->row();
    const int courseIndex = item->column() - 2;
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
        showInfo(this, QStringLiteral("已保存：%1 的 %2 成绩为 %3")
                          .arg(qs(studentNo), m_courseIds[courseIndex],
                               qs(util::formatDouble(value, 1))));
    } catch (const std::exception& error) {
        QMessageBox::warning(this, QStringLiteral("成绩未保存"), QString::fromUtf8(error.what()));
        m_scoreLoading = true;
        bool found = false;
        const double oldValue = m_grades.scoreOf(studentNo, courseId, found);
        item->setText(found ? qs(util::formatDouble(oldValue, 1)) : QString());
        m_scoreLoading = false;
    }
}



void AdminPage::importStudents()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("选择学生信息文件"),
                                                      QString(), QStringLiteral("文本文件 (*.txt *.csv);;所有文件 (*)"));
    if (path.isEmpty()) return;

    try {
        const ImportReport report = m_io.importStudents(m_user, ss(path));
        QString message = QStringLiteral("导入完成：成功 %1 条，失败 %2 条。\n格式：学号,姓名,性别,班级编号,联系电话")
                              .arg(report.success)
                              .arg(report.failed);
        const int show = qMin(10, static_cast<int>(report.errors.size()));
        for (int i = 0; i < show; ++i) message += QStringLiteral("\n") + qs(report.errors[i]);
        if (static_cast<int>(report.errors.size()) > show) {
            message += QStringLiteral("\n……其余 %1 条略").arg(report.errors.size() - show);
        }
        QMessageBox box(QMessageBox::Information, QStringLiteral("批量导入学生"), message, QMessageBox::Ok, this);
        box.exec();

        reloadAccounts();
        reloadStudents();
        reloadCatalog();
    } catch (const std::exception& error) {
        showError(this, error);
    }
}

void AdminPage::importScores()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("选择成绩文件"),
                                                      QString(), QStringLiteral("文本文件 (*.txt *.csv);;所有文件 (*)"));
    if (path.isEmpty()) return;

    try {
        const ImportReport report = m_io.importScores(m_user, ss(path));
        QString message = QStringLiteral("导入完成：成功 %1 条，失败 %2 条。\n格式：学号,课程号,成绩")
                              .arg(report.success)
                              .arg(report.failed);
        const int show = qMin(10, static_cast<int>(report.errors.size()));
        for (int i = 0; i < show; ++i) message += QStringLiteral("\n") + qs(report.errors[i]);
        if (static_cast<int>(report.errors.size()) > show) {
            message += QStringLiteral("\n……其余 %1 条略").arg(report.errors.size() - show);
        }
        QMessageBox box(QMessageBox::Information, QStringLiteral("批量导入成绩"), message, QMessageBox::Ok, this);
        box.exec();

        reloadScores();
        reloadStudents();
        reloadLogs();
    } catch (const std::exception& error) {
        showError(this, error);
    }
}
