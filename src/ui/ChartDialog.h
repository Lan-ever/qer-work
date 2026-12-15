#pragma once

#include <QDialog>

#include "repository/DataStore.h"
#include "service/StatisticsService.h"

#include <string>

class ChartDialog : public QDialog
{
    Q_OBJECT

public:
    ChartDialog(DataStore& store, StatisticsService& stats, const std::string& classId, QWidget* parent = nullptr);

private:
    QWidget* buildPie();
    QWidget* buildBar();

    DataStore& m_store;
    StatisticsService& m_stats;
    std::string m_classId;
    int m_counts[5] = {0, 0, 0, 0, 0};
    int m_total = 0;
};
