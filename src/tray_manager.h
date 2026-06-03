#pragma once
#include <QObject>
#include <QSystemTrayIcon>

class SchedulerWindow;

class TrayManager : public QObject {
    Q_OBJECT
public:
    explicit TrayManager(SchedulerWindow* window, QObject* parent = nullptr);

public slots:
    void notify(const QString& message);

private slots:
    void onTrayActivated(QSystemTrayIcon::ActivationReason reason);
    void toggleMainWindow();

private:
    QSystemTrayIcon* m_tray   = nullptr;
    SchedulerWindow* m_window = nullptr;
};
