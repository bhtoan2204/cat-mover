#include "tray_manager.h"
#include "scheduler_window.h"
#include <QApplication>
#include <QMenu>
#include <QPixmap>
#include <QPainter>
#include <QFont>

static QIcon catIcon() {
    QPixmap px(32, 32);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setFont(QFont("Segoe UI Emoji", 20));
    p.drawText(px.rect(), Qt::AlignCenter, "🐱");
    return QIcon(px);
}

TrayManager::TrayManager(SchedulerWindow* window, QObject* parent)
    : QObject(parent), m_window(window)
{
    m_tray = new QSystemTrayIcon(catIcon(), this);
    m_tray->setToolTip("Cat Mover — chạy ngầm");

    auto* menu    = new QMenu();
    auto* toggle  = menu->addAction("Hiện / Ẩn cửa sổ");
    menu->addSeparator();
    auto* quit    = menu->addAction("Thoát");

    connect(toggle, &QAction::triggered, this, &TrayManager::toggleMainWindow);
    connect(quit,   &QAction::triggered, qApp, &QApplication::quit);
    connect(m_tray, &QSystemTrayIcon::activated, this, &TrayManager::onTrayActivated);

    m_tray->setContextMenu(menu);
    m_tray->show();

    // First-run hint
    m_tray->showMessage("Cat Mover", "Đang chạy ngầm. Nhấp đôi để mở.", QSystemTrayIcon::Information, 3000);
}

void TrayManager::notify(const QString& message) {
    m_tray->showMessage("Cat Mover", message, QSystemTrayIcon::Information, 4000);
}

void TrayManager::onTrayActivated(QSystemTrayIcon::ActivationReason reason) {
    if (reason == QSystemTrayIcon::DoubleClick) toggleMainWindow();
}

void TrayManager::toggleMainWindow() {
    if (m_window->isVisible()) {
        m_window->hide();
    } else {
        m_window->show();
        m_window->raise();
        m_window->activateWindow();
    }
}
