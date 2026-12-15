#pragma once

#include <QAbstractItemView>
#include <QDesktopServices>
#include <QFileInfo>
#include <QHeaderView>
#include <QMessageBox>
#include <QString>
#include <QStringList>
#include <QTableWidget>
#include <QUrl>

#include <string>

inline QString qs(const std::string& text)
{
    return QString::fromStdString(text);
}

inline std::string ss(const QString& text)
{
    return text.toStdString();
}

inline void showError(QWidget* parent, const std::exception& error)
{
    QMessageBox::warning(parent, QStringLiteral("操作失败"), QString::fromUtf8(error.what()));
}

inline void showInfo(QWidget* parent, const QString& message)
{
    QMessageBox::information(parent, QStringLiteral("提示"), message);
}

inline void openLocalFile(const std::string& path)
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(qs(path)).absoluteFilePath()));
}

inline QTableWidget* makeTable(const QStringList& headers, QWidget* parent = nullptr)
{
    auto* table = new QTableWidget(0, headers.size(), parent);
    table->setHorizontalHeaderLabels(headers);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    table->horizontalHeader()->setDefaultSectionSize(120);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->verticalHeader()->setVisible(false);
    table->setAlternatingRowColors(true);
    return table;
}

inline void addRow(QTableWidget* table, const QStringList& values)
{
    const int row = table->rowCount();
    table->insertRow(row);
    for (int col = 0; col < values.size() && col < table->columnCount(); ++col) {
        auto* item = new QTableWidgetItem(values[col]);
        item->setTextAlignment(Qt::AlignCenter);
        table->setItem(row, col, item);
    }
}

inline void fitColumns(QTableWidget* table)
{
    if (!table || table->columnCount() == 0) return;
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    const int available = qMax(300, table->viewport()->width());
    const int width = available / table->columnCount();
    for (int i = 0; i < table->columnCount(); ++i) {
        table->setColumnWidth(i, width);
    }
}
