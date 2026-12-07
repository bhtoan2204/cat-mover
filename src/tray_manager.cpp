#include "tray_manager.h"
#include "scheduler_window.h"
#include "cat_art.h"
#include <QApplication>
#include <QMenu>
#include <QPixmap>

static QIcon catIcon() { return QIcon(CatArt::icon(64)); }

TrayManager::TrayManager(SchedulerWindow* window, QObject* parent)
    : QObject(parent), m_window(window)
{
    if (!QSystemTrayIcon::isSystemTrayAvailable()) return;

    m_tray = new QSystemTrayIcon(catIcon(), this);
    m_tray->setToolTip("Cat Mover — chạy ngầm");

    m_menu = new QMenu(m_window);
    auto* toggle = m_menu->addAction("Hiện / Ẩn cửa sổ");
    m_menu->addSeparator();
    auto* quit = m_menu->addAction("Thoát");

    connect(toggle, &QAction::triggered, this, &TrayManager::toggleMainWindow);
    connect(quit,   &QAction::triggered, qApp, &QApplication::quit);
    connect(m_tray, &QSystemTrayIcon::activated, this, &TrayManager::onTrayActivated);

    m_tray->setContextMenu(m_menu);
    m_tray->show();

    if (QSystemTrayIcon::supportsMessages()) {
        m_tray->showMessage(
            "Cat Mover", "Ứng dụng có thể chạy ngầm. Nhấp biểu tượng để hiện/ẩn.",
            QSystemTrayIcon::Information, 3000);
    }
}

bool TrayManager::isAvailable() const {
    return m_tray != nullptr;
}

void TrayManager::notify(const QString& message) {
    if (m_tray && QSystemTrayIcon::supportsMessages()) {
        m_tray->showMessage("Cat Mover", message, QSystemTrayIcon::Information, 4000);
        return;
    }

    QApplication::alert(m_window, 4000);
    QApplication::beep();
}

void TrayManager::onTrayActivated(QSystemTrayIcon::ActivationReason reason) {
    if (reason == QSystemTrayIcon::Trigger) {
        toggleMainWindow();
    } else if (reason == QSystemTrayIcon::DoubleClick) {
        m_window->showNormal();
        m_window->raise();
        m_window->activateWindow();
    }
}

void TrayManager::toggleMainWindow() {
    if (m_window->isVisible() && !m_window->isMinimized()) {
        m_window->hide();
    } else {
        m_window->showNormal();
        m_window->raise();
        m_window->activateWindow();
    }
}
