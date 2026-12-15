#include "ui/ChartDialog.h"

#include "ui/QtUtil.h"

#include <QBarCategoryAxis>
#include <QBarSeries>
#include <QBarSet>
#include <QChart>
#include <QChartView>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPieSeries>
#include <QPieSlice>
#include <QValueAxis>
#include <QVBoxLayout>

ChartDialog::ChartDialog(DataStore& store, StatisticsService& stats, const std::string& classId, QWidget* parent)
    : QDialog(parent), m_store(store), m_stats(stats), m_classId(classId)
{
    setWindowTitle(QStringLiteral("班级成绩分布图表"));
    resize(980, 460);

    for (const auto& score : m_store.scores()) {
        const StudentRecord* student = m_store.findStudent(score.studentNo());
        if (!student || student->classId != m_classId) continue;

        const double value = score.value();
        if (value >= 90) ++m_counts[0];
        else if (value >= 80) ++m_counts[1];
        else if (value >= 70) ++m_counts[2];
        else if (value >= 60) ++m_counts[3];
        else ++m_counts[4];
        ++m_total;
    }

    auto* layout = new QVBoxLayout(this);

    auto* title = new QLabel(QStringLiteral("%1 · 成绩分布（样本 %2 条）")
                                 .arg(qs(m_store.classNameOf(m_classId)))
                                 .arg(m_total));
    title->setStyleSheet(QStringLiteral("font-size:16px;font-weight:bold;color:#1F3864;padding:4px;"));
    layout->addWidget(title);

    auto* charts = new QHBoxLayout();
    charts->addWidget(buildPie());
    charts->addWidget(buildBar());
    layout->addLayout(charts);

    auto* closeButton = new QPushButton(QStringLiteral("关闭"));
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
    layout->addWidget(closeButton, 0, Qt::AlignRight);
}

QWidget* ChartDialog::buildPie()
{
    auto* series = new QPieSeries();
    const QStringList labels = {QStringLiteral("90-100"), QStringLiteral("80-89"), QStringLiteral("70-79"),
                                QStringLiteral("60-69"), QStringLiteral("<60")};
    const QList<QColor> colors = {QColor("#2E75B6"), QColor("#4EA3D9"), QColor("#7FC0A8"),
                                  QColor("#E8B45A"), QColor("#D9534F")};

    for (int i = 0; i < 5; ++i) {
        QPieSlice* slice = series->append(labels[i], m_counts[i]);
        slice->setColor(colors[i]);
        slice->setLabelVisible(m_counts[i] > 0);
        slice->setLabel(QStringLiteral("%1（%2）").arg(labels[i]).arg(m_counts[i]));
    }

    auto* chart = new QChart();
    chart->addSeries(series);
    chart->setTitle(QStringLiteral("成绩分布饼图"));
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);

    auto* view = new QChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);
    view->setMinimumSize(460, 340);
    return view;
}

QWidget* ChartDialog::buildBar()
{
    auto* set = new QBarSet(QStringLiteral("人数"));
    for (int count : m_counts) *set << count;

    auto* series = new QBarSeries();
    series->append(set);

    auto* chart = new QChart();
    chart->addSeries(series);
    chart->setTitle(QStringLiteral("分数段人数柱状图"));
    chart->legend()->setVisible(false);

    auto* axisX = new QBarCategoryAxis();
    axisX->append({QStringLiteral("90-100"), QStringLiteral("80-89"), QStringLiteral("70-79"),
                   QStringLiteral("60-69"), QStringLiteral("<60")});
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    int maximum = 1;
    for (int count : m_counts) maximum = qMax(maximum, count);
    auto* axisY = new QValueAxis();
    axisY->setRange(0, maximum + 1);
    axisY->setLabelFormat("%d");
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    auto* view = new QChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);
    view->setMinimumSize(440, 340);
    return view;
}
