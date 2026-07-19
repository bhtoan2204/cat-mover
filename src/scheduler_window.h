#pragma once
#include <QDateTime>
#include <QMainWindow>
#include <QDateTimeEdit>
#include <QListWidget>
#include <QLabel>
#include <QLineEdit>
#include <QTimer>
#include <QTime>
#include <QCheckBox>
#include <QString>
#include <vector>

class CatWindow;
class QCloseEvent;

class SchedulerWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit SchedulerWindow(QWidget* parent = nullptr);
    ~SchedulerWindow() override;

    void setCloseToTrayEnabled(bool enabled);

signals:
    void alarmTriggered(const QString& message);

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void addAlarm();
    void removeAlarm();
    void chooseMedia();
    void clearMedia();
    void checkAlarms();

private:
    struct Alarm {
        QDateTime dateTime;
        QTime repeatTime;
        QString mediaPath;
        bool repeatDaily = false;
        bool triggered   = false;
    };

    void setupUI();
    void loadAlarms();
    void saveAlarms() const;
    void sortAlarms();
    bool advanceDailyAlarm(Alarm& alarm, const QDateTime& now);
    void updateAlarmList();
    void updateStatus();
    QString mediaLabel(const QString& mediaPath) const;
    void triggerCat(int dueCount, const QString& mediaPath);

    QDateTimeEdit* m_dtEdit      = nullptr;
    QCheckBox*     m_repeatCheck = nullptr;
    QLineEdit*     m_mediaEdit   = nullptr;
    QListWidget*   m_alarmList   = nullptr;
    QLabel*        m_statusLabel = nullptr;
    QTimer*        m_checkTimer  = nullptr;
    CatWindow*     m_catWindow   = nullptr;
    bool           m_closeToTrayEnabled = false;

    std::vector<Alarm> m_alarms;
};
