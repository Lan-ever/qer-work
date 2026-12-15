#pragma once

#include <QStringList>
#include <QTabWidget>

#include "model/User.h"
#include "repository/DataStore.h"
#include "service/GradeService.h"
#include "service/ImportExportService.h"
#include "service/LogService.h"
#include "service/StatisticsService.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QTableWidget;
class QTableWidgetItem;

class TeacherPage : public QTabWidget
{
    Q_OBJECT

public:
    TeacherPage(DataStore& store,
                GradeService& grades,
                StatisticsService& stats,
                ImportExportService& io,
                LogService& log,
                const User& user,
                QWidget* parent = nullptr);

    QString currentClassId() const;

private:
    void buildStudents();
    void buildScores();
    void buildRanking();
    void buildStats();

    void reloadAll();
    void loadStudents();
    void loadScores();
    void loadRanking();
    void loadStats();

    void editPhone();
    void onScoreChanged(QTableWidgetItem* item);
    void exportScores();
    void exportRanking();
    void exportStats();
    void showChart();
    void importScores();

    DataStore& m_store;
    GradeService& m_grades;
    StatisticsService& m_stats;
    ImportExportService& m_io;
    LogService& m_log;
    const User& m_user;
    const Teacher* m_teacher = nullptr;

    QComboBox* m_classBox = nullptr;
    QLineEdit* m_search = nullptr;
    QLabel* m_scoreHint = nullptr;
    QLabel* m_statSummary = nullptr;

    QTableWidget* m_studentTable = nullptr;
    QTableWidget* m_scoreTable = nullptr;
    QTableWidget* m_rankTable = nullptr;
    QTableWidget* m_statTable = nullptr;

    QComboBox* m_rankType = nullptr;
    QComboBox* m_rankCourse = nullptr;
    QComboBox* m_rankOrder = nullptr;

    QStringList m_courseIds;
    bool m_loading = false;
};

