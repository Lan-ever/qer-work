#pragma once

#include <QStringList>
#include <QTabWidget>

#include "model/User.h"
#include "repository/DataStore.h"
#include "service/BackupService.h"
#include "service/GradeService.h"
#include "service/ImportExportService.h"
#include "service/LogService.h"

class QComboBox;
class QTableWidgetItem;
class QLineEdit;
class QListWidget;
class QTableWidget;

class AdminPage : public QTabWidget
{
    Q_OBJECT

public:
    AdminPage(DataStore& store,
              LogService& log,
              BackupService& backup,
              GradeService& grades,
              ImportExportService& io,
              const User& user,
              QWidget* parent = nullptr);

private:
    void buildAccounts();
    void buildStudents();
    void buildScores();
    void buildCatalog();
    void buildLogs();
    void buildBackup();

    void reloadAccounts();
    void reloadStudents();
    void reloadScores();
    void onScoreChanged(QTableWidgetItem* item);
    void reloadCatalog();
    void reloadLogs();
    void reloadBackups();

    void addStudentAccount();
    void importStudents();
    void importScores();
    void addTeacherAccount();
    void deleteAccount();
    void toggleAccount();
    void resetPassword();

    void editStudent();
    void deleteStudent();

    void addClass();
    void addCourse();

    void searchLogs();
    void exportLogs();
    void clearLogs();

    void createBackup();
    void restoreBackup();

    DataStore& m_store;
    LogService& m_log;
    BackupService& m_backup;
    GradeService& m_grades;
    ImportExportService& m_io;
    const User& m_user;

    QTableWidget* m_accountTable = nullptr;
    QTableWidget* m_studentTable = nullptr;
    QTableWidget* m_scoreTable = nullptr;
    QComboBox* m_scoreClass = nullptr;
    QStringList m_courseIds;
    bool m_scoreLoading = false;
    QComboBox* m_studentClass = nullptr;
    QTableWidget* m_classTable = nullptr;
    QTableWidget* m_courseTable = nullptr;
    QTableWidget* m_logTable = nullptr;
    QLineEdit* m_logSearch = nullptr;
    QListWidget* m_backupList = nullptr;
};




