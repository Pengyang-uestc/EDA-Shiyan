#include "app/c_services.h"
#include "app/main_window.h"
#include "app/local_services.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QPalette>
#include <QStandardPaths>
#include <QStyleFactory>
#include <QTemporaryDir>
#include <QTimer>

#ifndef EDA_DEFAULT_BOARD_DEMO
#define EDA_DEFAULT_BOARD_DEMO 0
#endif

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("EDA-Shiyan"));
    QApplication::setOrganizationName(QStringLiteral("EDA-Software-Design-I"));
    QApplication::setApplicationVersion(QStringLiteral("0.3.0"));
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QPalette palette;
    palette.setColor(QPalette::Window, QColor(QStringLiteral("#E5E8E8")));
    palette.setColor(QPalette::WindowText, QColor(QStringLiteral("#26343B")));
    palette.setColor(QPalette::Base, QColor(QStringLiteral("#FBFCFB")));
    palette.setColor(QPalette::AlternateBase, QColor(QStringLiteral("#F3F5F4")));
    palette.setColor(QPalette::Text, QColor(QStringLiteral("#26343B")));
    palette.setColor(QPalette::Button, QColor(QStringLiteral("#F4F6F6")));
    palette.setColor(QPalette::ButtonText, QColor(QStringLiteral("#26343B")));
    palette.setColor(QPalette::Highlight, QColor(QStringLiteral("#2E6874")));
    palette.setColor(QPalette::HighlightedText, Qt::white);
    QApplication::setPalette(palette);

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("EDA-Shiyan footprint and PCB editor"));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption screenshotOption(QStringLiteral("screenshot"),
                                        QStringLiteral("Save a window screenshot and exit."), QStringLiteral("path"));
    parser.addOption(screenshotOption);
    QCommandLineOption screenshotDirOption(
        QStringLiteral("screenshot-dir"),
        QStringLiteral("Save the seven B workflow screenshots into a directory and exit."), QStringLiteral("path"));
    parser.addOption(screenshotDirOption);
    QCommandLineOption screenshotLab1Option(
        QStringLiteral("screenshot-lab1"),
        QStringLiteral("Save the four C lab-1 footprint screenshots into a directory and exit."), QStringLiteral("path"));
    parser.addOption(screenshotLab1Option);
    QCommandLineOption screenshotCasesOption(
        QStringLiteral("screenshot-cases"),
        QStringLiteral("Save the TC-01A/03/09/10 evidence screenshots into a directory and exit."),
        QStringLiteral("path"));
    parser.addOption(screenshotCasesOption);
    QCommandLineOption boardDemoOption(QStringLiteral("board-demo"),
                                       QStringLiteral("Open the built-in PCB demonstration."));
    parser.addOption(boardDemoOption);
    parser.process(app);

    const QString casesDir = parser.value(screenshotCasesOption);
    // 用例截图会临时增删封装，改用独立的临时库，避免改动用户真实的 AppData 元件库。
    QTemporaryDir casesLibrary(QDir::tempPath() + QStringLiteral("/eda-cases-library-XXXXXX"));
    if (!casesDir.isEmpty() && !casesLibrary.isValid()) {
        qWarning("Failed to create temporary library for case screenshots");
        return 1;
    }
    QString libraryRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!casesDir.isEmpty())
        libraryRoot = casesLibrary.path();
    else if (libraryRoot.isEmpty())
        libraryRoot = QDir::current().filePath(QStringLiteral("library"));
    LocalLibraryService libraryService(libraryRoot);
    const auto seeded = seedExampleIfEmpty(libraryService);
    if (!seeded.ok)
        qWarning("Failed to initialize example library: %s", qPrintable(seeded.message));
    const auto resolver = [&libraryService](const QString& id) { return libraryService.load(id); };
    LayerModelService layerService;
    ManufacturingValidationService validationService(resolver);
    MainWindow window(&libraryService, &layerService, &validationService);
    if (parser.isSet(boardDemoOption) || EDA_DEFAULT_BOARD_DEMO)
        window.loadExampleBoard();
    window.show();

    const QString screenshotDir = parser.value(screenshotDirOption);
    if (!screenshotDir.isEmpty()) {
        const bool saved = window.captureWorkflowScreenshots(screenshotDir);
        qInfo("Workflow screenshots %s: %s", saved ? "saved" : "failed",
              qPrintable(QFileInfo(screenshotDir).absoluteFilePath()));
        return saved ? 0 : 1;
    }

    const QString lab1Dir = parser.value(screenshotLab1Option);
    if (!lab1Dir.isEmpty()) {
        const bool saved = window.captureLab1Screenshots(lab1Dir);
        qInfo("Lab1 screenshots %s: %s", saved ? "saved" : "failed", qPrintable(QFileInfo(lab1Dir).absoluteFilePath()));
        return saved ? 0 : 1;
    }

    if (!casesDir.isEmpty()) {
        const bool saved = window.captureCaseScreenshots(casesDir);
        qInfo("Case screenshots %s: %s", saved ? "saved" : "failed", qPrintable(QFileInfo(casesDir).absoluteFilePath()));
        return saved ? 0 : 1;
    }

    const QString screenshotPath = parser.value(screenshotOption);
    if (!screenshotPath.isEmpty()) {
        if (window.document()->mode() == Document::Mode::Board && !window.document()->boardData().instances.isEmpty()) {
            window.document()->setSelection({ObjectRef{ObjectType::Instance, eda::kInvalidId,
                                                       window.document()->boardData().instances.first().refdes, 0}});
        } else if (!window.document()->footprintData().pads.isEmpty()) {
            const auto padId = window.document()->footprintData().pads.first().id;
            window.document()->setSelection({ObjectRef{ObjectType::Pad, padId, {}, 0}});
        }
        QTimer::singleShot(700, &window, [&window, screenshotPath] {
            const QFileInfo info(screenshotPath);
            const bool saved = window.grab().save(screenshotPath);
            qInfo("Screenshot %s: %s", saved ? "saved" : "failed", qPrintable(info.absoluteFilePath()));
            QApplication::exit(saved ? 0 : 1);
        });
    }
    return app.exec();
}
