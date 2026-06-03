#pragma once
#include <QMainWindow>
#include <QDateTimeEdit>
#include <QListWidget>
#include <QLabel>
#include <QTimer>
#include <QCheckBox>
#include <vector>

class CatWindow;

class SchedulerWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit SchedulerWindow(QWidget* parent = nullptr);

signals:
    void alarmTriggered(const QString& message);

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void addAlarm();
    void removeAlarm();
    void checkAlarms();

private:
    struct Alarm {
        QDateTime dateTime;
        bool repeatDaily = false;
        bool triggered   = false;
    };

    void setupUI();
    void updateAlarmList();
    void updateStatus();
    void triggerCat();

    QDateTimeEdit* m_dtEdit      = nullptr;
    QCheckBox*     m_repeatCheck = nullptr;
    QListWidget*   m_alarmList   = nullptr;
    QLabel*        m_statusLabel = nullptr;
    QTimer*        m_checkTimer  = nullptr;
    CatWindow*     m_catWindow   = nullptr;

    std::vector<Alarm> m_alarms;
};
