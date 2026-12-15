#include <QApplication>
#include <QCoreApplication>
#include <QMessageBox>

#include "repository/DataStore.h"
#include "service/AuthService.h"
#include "service/BackupService.h"
#include "service/GradeService.h"
#include "service/ImportExportService.h"
#include "service/LogService.h"
#include "service/StatisticsService.h"
#include "ui/MainWindow.h"

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("StudentScoreSystem"));
    QApplication::setStyle(QStringLiteral("Fusion"));
    app.setStyleSheet(QStringLiteral(
        "QWidget{font-family:'Microsoft YaHei';font-size:13px;}"
        "QTableWidget{gridline-color:#D0D7E2;alternate-background-color:#F7F9FC;}"
        "QHeaderView::section{background:#E8EEF6;padding:6px;border:1px solid #D0D7E2;}"));

    DataStore store(QCoreApplication::applicationDirPath().toStdString());
    try {
        store.ensureLoaded();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, QStringLiteral("启动失败"), QString::fromUtf8(error.what()));
        return 1;
    }

    LogService log(store.logDir());
    AuthService auth(store, log);
    GradeService grades(store, log);
    StatisticsService stats(store);
    ImportExportService io(store, log, grades, stats);
    BackupService backup(store);

    MainWindow window(store, log, auth, grades, stats, io, backup);
    window.showMaximized();
    return app.exec();
}



