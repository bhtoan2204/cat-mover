#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include "cat_art.h"
#include "scheduler_window.h"
#include "tray_manager.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName("Cat Mover");
    app.setApplicationName("Cat Mover");
    app.setApplicationVersion("1.1.0");
    app.setWindowIcon(QIcon(CatArt::icon(256)));

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption background("background", "Start hidden in the system tray.");
    QCommandLineOption exportIcon("export-icon", "Write the app icon PNG to <file> and exit.", "file");
    parser.addOption(background);
    parser.addOption(exportIcon);
    parser.process(app);

    if (parser.isSet(exportIcon)) {
        return CatArt::icon(256).save(parser.value(exportIcon), "PNG") ? 0 : 1;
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
