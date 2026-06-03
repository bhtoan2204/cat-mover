#include "scheduler_window.h"
#include "cat_window.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QCloseEvent>
#include <QMessageBox>
#include <algorithm>

SchedulerWindow::SchedulerWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_catWindow(new CatWindow(this))
{
    setupUI();

    m_checkTimer = new QTimer(this);
    connect(m_checkTimer, &QTimer::timeout, this, &SchedulerWindow::checkAlarms);
    m_checkTimer->start(1000);
}

void SchedulerWindow::setupUI() {
    setWindowTitle("Cat Mover — Hẹn giờ mèo");
    setMinimumWidth(400);

    auto* central = new QWidget(this);
    setCentralWidget(central);

    auto* mainLayout = new QVBoxLayout(central);
    mainLayout->setSpacing(12);
    mainLayout->setContentsMargins(16, 16, 16, 16);

    // ── Scheduler group ────────────────────────────────────────────────────
    auto* schedGroup  = new QGroupBox("Hẹn giờ mới", central);
    auto* schedLayout = new QVBoxLayout(schedGroup);

    m_dtEdit = new QDateTimeEdit(QDateTime::currentDateTime().addSecs(60), schedGroup);
    m_dtEdit->setDisplayFormat("dd/MM/yyyy  HH:mm:ss");
    m_dtEdit->setCalendarPopup(true);
    m_dtEdit->setMinimumDateTime(QDateTime::currentDateTime());
    schedLayout->addWidget(m_dtEdit);

    m_repeatCheck = new QCheckBox("Lặp lại hàng ngày", schedGroup);
    schedLayout->addWidget(m_repeatCheck);

    auto* addBtn = new QPushButton("＋  Thêm lịch hẹn", schedGroup);
    addBtn->setStyleSheet(
        "QPushButton { background:#4CAF50; color:white; border-radius:5px; padding:7px; font-weight:bold; }"
        "QPushButton:hover { background:#388E3C; }");
    connect(addBtn, &QPushButton::clicked, this, &SchedulerWindow::addAlarm);
    schedLayout->addWidget(addBtn);

    mainLayout->addWidget(schedGroup);

    // ── Alarm list group ───────────────────────────────────────────────────
    auto* listGroup  = new QGroupBox("Lịch hẹn đã đặt", central);
    auto* listLayout = new QVBoxLayout(listGroup);

    m_alarmList = new QListWidget(listGroup);
    m_alarmList->setMinimumHeight(130);
    listLayout->addWidget(m_alarmList);

    auto* removeBtn = new QPushButton("✕  Xóa lịch đã chọn", listGroup);
    removeBtn->setStyleSheet(
        "QPushButton { background:#f44336; color:white; border-radius:5px; padding:7px; font-weight:bold; }"
        "QPushButton:hover { background:#c62828; }");
    connect(removeBtn, &QPushButton::clicked, this, &SchedulerWindow::removeAlarm);
    listLayout->addWidget(removeBtn);

    mainLayout->addWidget(listGroup);

    // ── Status ─────────────────────────────────────────────────────────────
    m_statusLabel = new QLabel("Chưa có lịch hẹn nào.", central);
    m_statusLabel->setStyleSheet("QLabel { color:#666; font-style:italic; padding:4px 0; }");
    mainLayout->addWidget(m_statusLabel);
}

void SchedulerWindow::addAlarm() {
    QDateTime when = m_dtEdit->dateTime();
    if (when <= QDateTime::currentDateTime()) {
        QMessageBox::warning(this, "Lỗi", "Vui lòng chọn thời gian trong tương lai.");
        return;
    }
    m_alarms.push_back({when, m_repeatCheck->isChecked(), false});
    updateAlarmList();
    updateStatus();
}

void SchedulerWindow::removeAlarm() {
    int row = m_alarmList->currentRow();
    if (row < 0 || row >= (int)m_alarms.size()) return;
    m_alarms.erase(m_alarms.begin() + row);
    updateAlarmList();
    updateStatus();
}

void SchedulerWindow::checkAlarms() {
    QDateTime now = QDateTime::currentDateTime();
    bool dirty = false;

    for (auto& alarm : m_alarms) {
        qint64 diff = alarm.dateTime.secsTo(now);
        if (diff >= 0 && diff < 3) {
            triggerCat();
            dirty = true;
            if (alarm.repeatDaily)
                alarm.dateTime = alarm.dateTime.addDays(1);
            else
                alarm.triggered = true;
        }
    }

    m_alarms.erase(
        std::remove_if(m_alarms.begin(), m_alarms.end(),
                       [](const Alarm& a) { return a.triggered; }),
        m_alarms.end());

    if (dirty) {
        updateAlarmList();
        updateStatus();
    }
}

void SchedulerWindow::updateAlarmList() {
    m_alarmList->clear();
    for (const auto& alarm : m_alarms) {
        QString text = alarm.dateTime.toString("dd/MM/yyyy  HH:mm:ss");
        if (alarm.repeatDaily) text += "  (hàng ngày)";
        m_alarmList->addItem(text);
    }
}

void SchedulerWindow::updateStatus() {
    QDateTime next;
    for (const auto& a : m_alarms) {
        if (!next.isValid() || a.dateTime < next) next = a.dateTime;
    }
    if (next.isValid())
        m_statusLabel->setText("Lịch tiếp theo: " + next.toString("dd/MM/yyyy  HH:mm:ss"));
    else
        m_statusLabel->setText("Chưa có lịch hẹn nào.");
}

void SchedulerWindow::triggerCat() {
    m_catWindow->showCat();
    emit alarmTriggered("Mèo xuất hiện!");
}

void SchedulerWindow::closeEvent(QCloseEvent* event) {
    hide();
    event->ignore();
}
