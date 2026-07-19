#include "tray_manager.h"
#include "scheduler_window.h"
#include <QApplication>
#include <QMenu>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

static QIcon catIcon() {
    QPixmap px(32, 32);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing);

    QPainterPath head;
    head.moveTo(6, 12);
    head.lineTo(7, 4);
    head.lineTo(13, 9);
    head.cubicTo(17, 7, 20, 8, 22, 9);
    head.lineTo(27, 4);
    head.lineTo(27, 14);
    head.cubicTo(29, 24, 23, 29, 16, 29);
    head.cubicTo(8, 29, 3, 24, 5, 15);
    head.closeSubpath();

    p.setPen(QPen(QColor("#5d4037"), 1.5));
    p.setBrush(QColor("#ffb74d"));
    p.drawPath(head);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#4e342e"));
    p.drawEllipse(QPointF(11.5, 17), 1.5, 2.0);
    p.drawEllipse(QPointF(21.5, 17), 1.5, 2.0);
    p.drawEllipse(QPointF(16.5, 21), 1.3, 1.0);
    p.end();
    return QIcon(px);
}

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
