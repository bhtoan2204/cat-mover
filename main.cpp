#include <QApplication>
#include "scheduler_window.h"
#include "tray_manager.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName("Cat Mover");
    app.setApplicationName("Cat Mover");
    app.setApplicationVersion("1.0.0");

    SchedulerWindow window;
    TrayManager     tray(&window);
    window.setCloseToTrayEnabled(tray.isAvailable());
    app.setQuitOnLastWindowClosed(!tray.isAvailable());

    QObject::connect(&window, &SchedulerWindow::alarmTriggered,
                     &tray,   &TrayManager::notify);

    window.show();
    return app.exec();
}
