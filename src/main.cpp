#include "main_window.h"
#include "storage.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QMessageBox>
#include <QStandardPaths>
#include <QTimer>

#include <exception>
#include <stdexcept>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("RecipePlanner"));

    QCommandLineParser parser;
    const QCommandLineOption checkOption(QStringLiteral("check-startup"),
        QStringLiteral("Открыть и закрыть окно для проверки запуска."), QStringLiteral("folder"),
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    parser.addOption(checkOption);
    parser.process(app);
    if (parser.isSet(checkOption)) {
        QTimer::singleShot(0, &app, &QApplication::closeAllWindows);
    }

    try {
        const QString folder = parser.value(checkOption);
        if (folder.isEmpty() || !QDir().mkpath(folder)) {
            throw std::runtime_error("Не удалось создать папку для базы данных.");
        }

        meals::Storage storage(QDir(folder).filePath(QStringLiteral("recipes.sqlite")));
        meals::MainWindow window(storage);
        window.show();
        return app.exec();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, QStringLiteral("Ошибка запуска"), QString::fromUtf8(error.what()));
        return 1;
    }
}
