#include "ui/MainWindow.h"

#include "ui/AdminPage.h"
#include "ui/QtUtil.h"
#include "ui/StudentPage.h"
#include "ui/TeacherPage.h"

#include <QFormLayout>
#include <QDialog>
#include <QDialogButtonBox>
#include <QGuiApplication>
#include <QScreen>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>

MainWindow::MainWindow(DataStore& store,
                       LogService& log,
                       AuthService& auth,
                       GradeService& grades,
                       StatisticsService& stats,
                       ImportExportService& io,
                       BackupService& backup,
                       QWidget* parent)
    : QMainWindow(parent),
      m_store(store),
      m_log(log),
      m_auth(auth),
      m_grades(grades),
      m_stats(stats),
      m_io(io),
      m_backup(backup)
{
    setWindowTitle(QStringLiteral("学生成绩管理系统"));
    resize(980, 660);
    if (QScreen* screen = QGuiApplication::primaryScreen()) {
        const QRect available = screen->availableGeometry();
        move(available.center() - QPoint(width() / 2, height() / 2));
    }

    m_stack = new QStackedWidget(this);
    setCentralWidget(m_stack);

    buildLoginPage();
    m_stack->addWidget(m_loginPage);
    m_stack->setCurrentWidget(m_loginPage);
}

void MainWindow::buildLoginPage()
{
    m_loginPage = new QWidget(this);
    auto* outer = new QVBoxLayout(m_loginPage);
    outer->addStretch();

    auto* panel = new QWidget(m_loginPage);
    panel->setFixedWidth(420);
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(28, 28, 28, 28);
    layout->setSpacing(12);

    auto* title = new QLabel(QStringLiteral("学生成绩管理系统"), panel);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(QStringLiteral("font-size:24px;font-weight:bold;color:#1F3864;"));

    auto* subtitle = new QLabel(QStringLiteral("面向对象程序设计（C++）课程实践"), panel);
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setStyleSheet(QStringLiteral("color:#777;"));

    m_account = new QLineEdit(panel);
    m_account->setPlaceholderText(QStringLiteral("账号"));
    m_password = new QLineEdit(panel);
    m_password->setPlaceholderText(QStringLiteral("密码"));
    m_password->setEchoMode(QLineEdit::Password);

    auto* loginButton = new QPushButton(QStringLiteral("登 录"), panel);
    loginButton->setDefault(true);

    m_loginMessage = new QLabel(panel);
    m_loginMessage->setStyleSheet(QStringLiteral("color:#C00000;"));
    m_loginMessage->setWordWrap(true);
    m_loginMessage->setMinimumHeight(24);

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(10);
    layout->addWidget(m_account);
    layout->addWidget(m_password);
    layout->addWidget(loginButton);
    layout->addWidget(m_loginMessage);
    layout->addStretch();

    outer->addWidget(panel, 0, Qt::AlignCenter);
    outer->addStretch();

    panel->setStyleSheet(QStringLiteral(
        "QWidget{background:#FFFFFF;border-radius:10px;}"
        "QLineEdit{border:1px solid #C8D0DA;border-radius:6px;padding:8px;font-size:14px;}"
        "QPushButton{background:#1F3864;color:white;border:none;border-radius:6px;padding:10px;font-size:15px;}"
        "QPushButton:hover{background:#2B4C85;}"));

    m_loginPage->setStyleSheet(QStringLiteral("background:#EEF2F7;"));

    auto submit = [this]() { tryLogin(); };
    connect(loginButton, &QPushButton::clicked, this, submit);
    connect(m_password, &QLineEdit::returnPressed, this, submit);
    connect(m_account, &QLineEdit::returnPressed, this, [this]() { m_password->setFocus(); });
}

void MainWindow::tryLogin()
{
    m_loginMessage->clear();
    const std::string account = ss(m_account->text().trimmed());
    const std::string password = ss(m_password->text());
    if (account.empty() || password.empty()) {
        m_loginMessage->setText(QStringLiteral("请输入账号和密码"));
        return;
    }

    try {
        m_user = m_auth.login(account, password);
    } catch (const std::exception& error) {
        m_loginMessage->setText(QString::fromUtf8(error.what()));
        m_password->clear();
        return;
    }

    m_password->clear();
    buildWorkspace();
}

void MainWindow::buildWorkspace()
{
    if (m_workPage) {
        m_stack->removeWidget(m_workPage);
        delete m_workPage;
        m_workPage = nullptr;
    }

    m_workPage = new QWidget(this);
    auto* layout = new QVBoxLayout(m_workPage);
    layout->setContentsMargins(0, 0, 0, 0);

    auto* header = new QWidget(m_workPage);
    header->setStyleSheet(QStringLiteral("background:#1F3864;"));
    auto* headerLayout = new QHBoxLayout(header);
    m_header = new QLabel(header);
    m_header->setStyleSheet(QStringLiteral("color:white;font-size:16px;font-weight:bold;padding:6px;"));
    auto* logoutButton = new QPushButton(QStringLiteral("退出登录"), header);
    logoutButton->setStyleSheet(QStringLiteral(
        "QPushButton{background:#FFFFFF;color:#1F3864;border-radius:4px;padding:6px 14px;}"));
    auto* passwordButton = new QPushButton(QStringLiteral("修改密码"), header);
    passwordButton->setStyleSheet(QStringLiteral(
        "QPushButton{background:#FFFFFF;color:#1F3864;border-radius:4px;padding:6px 14px;}"));
    headerLayout->addWidget(m_header);
    headerLayout->addStretch();
    headerLayout->addWidget(passwordButton);
    headerLayout->addWidget(logoutButton);
    layout->addWidget(header);

    auto* body = new QWidget(m_workPage);
    auto* bodyLayout = new QHBoxLayout(body);
    bodyLayout->setContentsMargins(0, 0, 0, 0);

    m_nav = new QListWidget(body);
    m_nav->setFixedWidth(190);
    m_nav->setStyleSheet(QStringLiteral(
        "QListWidget{border:none;background:#F5F7FA;font-size:14px;}"
        "QListWidget::item{padding:12px 16px;}"
        "QListWidget::item:selected{background:#DCE6F2;color:#1F3864;font-weight:bold;}"));

    m_pages = new QStackedWidget(body);
    bodyLayout->addWidget(m_nav);
    bodyLayout->addWidget(m_pages, 1);
    layout->addWidget(body, 1);

    QTabWidget* page = nullptr;
    if (m_user->role() == Role::Student) {
        page = new StudentPage(m_store, m_auth, m_grades, m_stats, m_io, m_log, *m_user, m_pages);
    } else if (m_user->role() == Role::Teacher) {
        page = new TeacherPage(m_store, m_grades, m_stats, m_io, m_log, *m_user, m_pages);
    } else {
        page = new AdminPage(m_store, m_log, m_backup, m_grades, m_io, *m_user, m_pages);
    }

    // 保留 tabBar，否则 QTabWidget 的 cornerWidget（导出/图表按钮）会被一起隐藏
    m_pages->addWidget(page);
    m_header->setText(QStringLiteral("%1（%2）").arg(qs(m_user->name()), qs(roleName(m_user->role()))));

    for (int i = 0; i < page->count(); ++i) {
        m_nav->addItem(page->tabText(i));
    }
    connect(m_nav, &QListWidget::currentRowChanged, this, [page](int row) {
        if (row >= 0) page->setCurrentIndex(row);
    });
    m_nav->setCurrentRow(0);

    connect(logoutButton, &QPushButton::clicked, this, &MainWindow::logout);
    connect(passwordButton, &QPushButton::clicked, this, &MainWindow::changePassword);

    m_stack->addWidget(m_workPage);
    m_stack->setCurrentWidget(m_workPage);
}

void MainWindow::logout()
{
    if (m_workPage) {
        m_stack->removeWidget(m_workPage);
        delete m_workPage;
        m_workPage = nullptr;
    }
    m_user.reset();
    m_nav = nullptr;
    m_pages = nullptr;
    m_header = nullptr;
    m_stack->setCurrentWidget(m_loginPage);
    m_account->setFocus();
}
void MainWindow::changePassword()
{
    if (!m_user) return;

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
        m_auth.changePassword(*m_user, ss(oldEdit->text()), ss(newEdit->text()));
        showInfo(this, QStringLiteral("密码修改成功，下次登录请使用新密码"));
    } catch (const std::exception& error) {
        showError(this, error);
    }
}

