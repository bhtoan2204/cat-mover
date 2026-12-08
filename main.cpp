#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QPalette>
#include <QStyleFactory>
#include "cat_art.h"
#include "scheduler_window.h"
#include "tray_manager.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    // Always use our own light pastel look, even when Windows is in dark mode
    // (otherwise native dark widgets mix with the pink styling and become unreadable).
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette pal;
    pal.setColor(QPalette::Window, QColor("#FFF5F9"));
    pal.setColor(QPalette::WindowText, QColor("#5B3A4B"));
    pal.setColor(QPalette::Base, QColor("#FFFFFF"));
    pal.setColor(QPalette::AlternateBase, QColor("#FFF3F8"));
    pal.setColor(QPalette::Text, QColor("#5B3A4B"));
    pal.setColor(QPalette::Button, QColor("#FFE8F1"));
    pal.setColor(QPalette::ButtonText, QColor("#C2417A"));
    pal.setColor(QPalette::Highlight, QColor("#FF7EB6"));
    pal.setColor(QPalette::HighlightedText, Qt::white);
    pal.setColor(QPalette::ToolTipBase, QColor("#FFFFFF"));
    pal.setColor(QPalette::ToolTipText, QColor("#5B3A4B"));
    app.setPalette(pal);

    app.setOrganizationName("Cat Mover");
    app.setApplicationName("Cat Mover");
    app.setApplicationVersion("1.2.1");
    // Name shown to the user. (Organization/application names above stay as they are so
    // saved alarms keep loading from the same settings location.)
    app.setApplicationDisplayName("Cam");
    app.setWindowIcon(QIcon(CatArt::icon(256)));

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption background("background", "Start hidden in the system tray.");
    QCommandLineOption exportIcon("export-icon", "Write the app icon PNG to <file> and exit.", "file");
    QCommandLineOption iconSize("icon-size", "Pixel size for --export-icon (default 256).", "px", "256");
    parser.addOption(background);
    parser.addOption(exportIcon);
    parser.addOption(iconSize);
    parser.process(app);

    if (parser.isSet(exportIcon)) {
        return CatArt::icon(qBound(16, parser.value(iconSize).toInt(), 512)).save(parser.value(exportIcon), "PNG") ? 0 : 1;
    }

    SchedulerWindow window;
    TrayManager     tray(&window);
    window.setCloseToTrayEnabled(tray.isAvailable());
    app.setQuitOnLastWindowClosed(!tray.isAvailable());

    QObject::connect(&window, &SchedulerWindow::alarmTriggered,
                     &tray,   &TrayManager::notify);

    if (!(parser.isSet(background) && tray.isAvailable())) window.show();
    return app.exec();
}
