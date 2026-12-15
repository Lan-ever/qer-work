#pragma once

#include <QTabWidget>

#include "model/User.h"
#include "repository/DataStore.h"
#include "service/AuthService.h"
#include "service/GradeService.h"
#include "service/ImportExportService.h"
#include "service/LogService.h"
#include "service/StatisticsService.h"

class QLabel;
class QTableWidget;

class StudentPage : public QTabWidget
{
    Q_OBJECT

public:
    StudentPage(DataStore& store,
                AuthService& auth,
                GradeService& grades,
                StatisticsService& stats,
                ImportExportService& io,
                LogService& log,
                const User& user,
                QWidget* parent = nullptr);

private:
    void buildProfile();
    void buildScores();
    void buildStats();
    void buildLoginRecords();
    void exportReport();
    void changePassword();

    DataStore& m_store;
    AuthService& m_auth;
    GradeService& m_grades;
    StatisticsService& m_stats;
    ImportExportService& m_io;
    LogService& m_log;
    const User& m_user;
    const Student* m_student = nullptr;

    QLabel* m_summary = nullptr;
    QLabel* m_statSummary = nullptr;
    QTableWidget* m_scoreTable = nullptr;
    QTableWidget* m_statTable = nullptr;
    QTableWidget* m_recordTable = nullptr;
};

