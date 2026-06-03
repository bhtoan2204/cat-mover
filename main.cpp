#include <QApplication>
#include "scheduler_window.h"
#include "tray_manager.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    app.setApplicationName("Cat Mover");

    SchedulerWindow window;
    TrayManager     tray(&window);

    QObject::connect(&window, &SchedulerWindow::alarmTriggered,
                     &tray,   &TrayManager::notify);

    window.show();
    return app.exec();
}
