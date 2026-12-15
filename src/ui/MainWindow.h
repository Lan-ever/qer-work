#pragma once

#include <QMainWindow>

#include <memory>

#include "model/User.h"
#include "repository/DataStore.h"
#include "service/AuthService.h"
#include "service/BackupService.h"
#include "service/GradeService.h"
#include "service/ImportExportService.h"
#include "service/LogService.h"
#include "service/StatisticsService.h"

class QLabel;
class QLineEdit;
class QListWidget;
class QStackedWidget;
class QWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(DataStore& store,
               LogService& log,
               AuthService& auth,
               GradeService& grades,
               StatisticsService& stats,
               ImportExportService& io,
               BackupService& backup,
               QWidget* parent = nullptr);

    ~MainWindow() override = default;

private:
    void buildLoginPage();
    void tryLogin();
    void buildWorkspace();
    void logout();
    void changePassword();

    DataStore& m_store;
    LogService& m_log;
    AuthService& m_auth;
    GradeService& m_grades;
    StatisticsService& m_stats;
    ImportExportService& m_io;
    BackupService& m_backup;

    std::unique_ptr<User> m_user;

    QStackedWidget* m_stack = nullptr;
    QWidget* m_loginPage = nullptr;
    QWidget* m_workPage = nullptr;

    QLineEdit* m_account = nullptr;
    QLineEdit* m_password = nullptr;
    QLabel* m_loginMessage = nullptr;

    QLabel* m_header = nullptr;
    QListWidget* m_nav = nullptr;
    QStackedWidget* m_pages = nullptr;
};



