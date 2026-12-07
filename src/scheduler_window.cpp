#include "scheduler_window.h"
#include "cat_window.h"
#include <QVBoxLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QCloseEvent>
#include <QDebug>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QSettings>
#include <algorithm>

namespace {
constexpr auto kAlarmSettingsKey = "alarms";
constexpr auto kWindowGeometryKey = "window/geometry";
constexpr int kMaximumStoredAlarms = 1000;
}

SchedulerWindow::SchedulerWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_catWindow(new CatWindow(this))
{
    setupUI();
    loadAlarms();

    QSettings settings;
    const QByteArray geometry = settings.value(kWindowGeometryKey).toByteArray();
    if (!geometry.isEmpty()) restoreGeometry(geometry);

    m_checkTimer = new QTimer(this);
    connect(m_checkTimer, &QTimer::timeout, this, &SchedulerWindow::checkAlarms);
    m_checkTimer->start(1000);
}

SchedulerWindow::~SchedulerWindow() {
    saveAlarms();
    QSettings settings;
    settings.setValue(kWindowGeometryKey, saveGeometry());
}

void SchedulerWindow::setCloseToTrayEnabled(bool enabled) {
    m_closeToTrayEnabled = enabled;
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

    m_modeTabs = new QTabWidget(schedGroup);

    auto* fixedPage = new QWidget(m_modeTabs);
    auto* fixedLayout = new QVBoxLayout(fixedPage);
    m_dtEdit = new QDateTimeEdit(QDateTime::currentDateTime().addSecs(60), fixedPage);
    m_dtEdit->setDisplayFormat("dd/MM/yyyy  HH:mm:ss");
    m_dtEdit->setCalendarPopup(true);
    m_dtEdit->setMinimumDateTime(QDateTime::currentDateTime());
    fixedLayout->addWidget(m_dtEdit);
    m_modeTabs->addTab(fixedPage, "⏰ Giờ cố định");

    auto* countdownPage = new QWidget(m_modeTabs);
    auto* countdownLayout = new QVBoxLayout(countdownPage);
    m_durationEdit = new QTimeEdit(QTime(0, 5, 0), countdownPage);
    m_durationEdit->setDisplayFormat("HH 'giờ' mm 'phút' ss 'giây'");
    countdownLayout->addWidget(m_durationEdit);
    auto* presetLayout = new QHBoxLayout();
    for (int minutes : {1, 5, 10, 25}) {
        auto* preset = new QPushButton(QString("%1 phút").arg(minutes), countdownPage);
        connect(preset, &QPushButton::clicked, this, [this, minutes]() {
            m_durationEdit->setTime(QTime(minutes / 60, minutes % 60, 0));
        });
        presetLayout->addWidget(preset);
    }
    countdownLayout->addLayout(presetLayout);
    m_modeTabs->addTab(countdownPage, "⏳ Đếm ngược");
    schedLayout->addWidget(m_modeTabs);

    m_repeatCheck = new QCheckBox("Lặp lại hàng ngày", schedGroup);
    schedLayout->addWidget(m_repeatCheck);
    connect(m_modeTabs, &QTabWidget::currentChanged, this, [this](int index) {
        // Repeating only makes sense for a fixed time of day.
        m_repeatCheck->setEnabled(index == 0);
        if (index != 0) m_repeatCheck->setChecked(false);
    });

    m_soundCheck = new QCheckBox("🐱 Mèo kêu khi đến giờ", schedGroup);
    m_soundCheck->setChecked(true);
    schedLayout->addWidget(m_soundCheck);

    auto* mediaLayout = new QHBoxLayout();
    m_mediaEdit = new QLineEdit(schedGroup);
    m_mediaEdit->setReadOnly(true);
    m_mediaEdit->setPlaceholderText("Dùng GIF mặc định");
    mediaLayout->addWidget(m_mediaEdit, 1);

    auto* chooseMediaBtn = new QPushButton("Chọn ảnh/GIF", schedGroup);
    connect(chooseMediaBtn, &QPushButton::clicked, this, &SchedulerWindow::chooseMedia);
    mediaLayout->addWidget(chooseMediaBtn);

    auto* clearMediaBtn = new QPushButton("Mặc định", schedGroup);
    connect(clearMediaBtn, &QPushButton::clicked, this, &SchedulerWindow::clearMedia);
    mediaLayout->addWidget(clearMediaBtn);
    schedLayout->addLayout(mediaLayout);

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
    const QDateTime now = QDateTime::currentDateTime();
    const bool countdown = m_modeTabs->currentIndex() == 1;
    if (countdown && QTime(0, 0).secsTo(m_durationEdit->time()) <= 0) {
        QMessageBox::warning(this, "Lỗi", "Vui lòng đặt thời gian đếm ngược lớn hơn 0.");
        return;
    }
    const QDateTime when = selectedDateTime();
    if (when <= now) {
        m_dtEdit->setMinimumDateTime(now);
        m_dtEdit->setDateTime(now.addSecs(60));
        QMessageBox::warning(this, "Lỗi", "Vui lòng chọn thời gian trong tương lai.");
        return;
    }

    const QString mediaPath = m_mediaEdit->text().trimmed();
    if (!mediaPath.isEmpty() && !QFileInfo::exists(mediaPath)) {
        QMessageBox::warning(this, "Lỗi", "File ảnh/GIF đã chọn không còn tồn tại.");
        return;
    }

    m_alarms.push_back({when, when.time(), mediaPath,
                        m_repeatCheck->isChecked() && !countdown, false,
                        m_soundCheck->isChecked()});
    sortAlarms();
    saveAlarms();
    updateAlarmList();
    updateStatus();

    m_dtEdit->setMinimumDateTime(now);
    m_dtEdit->setDateTime(now.addSecs(60));
    clearMedia();
}

QDateTime SchedulerWindow::selectedDateTime() const {
    if (m_modeTabs->currentIndex() == 1) {
        const int seconds = QTime(0, 0).secsTo(m_durationEdit->time());
        return QDateTime::currentDateTime().addSecs(seconds);
    }
    return m_dtEdit->dateTime();
}

void SchedulerWindow::removeAlarm() {
    int row = m_alarmList->currentRow();
    if (row < 0 || row >= (int)m_alarms.size()) return;
    m_alarms.erase(m_alarms.begin() + row);
    saveAlarms();
    updateAlarmList();
    updateStatus();
}

void SchedulerWindow::chooseMedia() {
    const QString path = QFileDialog::getOpenFileName(
        this,
        "Chọn ảnh hoặc GIF",
        QString(),
        "Ảnh và GIF (*.gif *.png *.jpg *.jpeg *.bmp *.webp);;Tất cả file (*)");
    if (!path.isEmpty()) m_mediaEdit->setText(path);
}

void SchedulerWindow::clearMedia() {
    m_mediaEdit->clear();
}

void SchedulerWindow::checkAlarms() {
    QDateTime now = QDateTime::currentDateTime();
    bool dirty = false;
    int dueCount = 0;
    QString dueMediaPath;
    bool dueSound = false;

    for (auto& alarm : m_alarms) {
        if (!alarm.dateTime.isValid()) {
            alarm.triggered = true;
            dirty = true;
            continue;
        }

        if (alarm.dateTime <= now) {
            ++dueCount;
            if (dueMediaPath.isEmpty()) dueMediaPath = alarm.mediaPath;
            dueSound = dueSound || alarm.sound;
            dirty = true;
            if (alarm.repeatDaily) {
                if (!advanceDailyAlarm(alarm, now)) alarm.triggered = true;
            } else {
                alarm.triggered = true;
            }
        }
    }

    m_alarms.erase(
        std::remove_if(m_alarms.begin(), m_alarms.end(),
                       [](const Alarm& a) { return a.triggered; }),
        m_alarms.end());

    if (dirty) {
        sortAlarms();
        saveAlarms();
        updateAlarmList();
        updateStatus();
    }

    if (dueCount > 0) triggerCat(dueCount, dueMediaPath, dueSound);
    refreshCountdown();
}

void SchedulerWindow::loadAlarms() {
    QSettings settings;
    const int storedCount = settings.beginReadArray(kAlarmSettingsKey);
    const int count = std::clamp(storedCount, 0, kMaximumStoredAlarms);
    bool invalidData = storedCount != count;
    m_alarms.reserve(count);
    for (int i = 0; i < count; ++i) {
        settings.setArrayIndex(i);
        const QDateTime dateTime = settings.value("dateTime").toDateTime();
        if (!dateTime.isValid()) {
            invalidData = true;
            continue;
        }
        QTime repeatTime = settings.value("repeatTime", dateTime.time()).toTime();
        if (!repeatTime.isValid()) repeatTime = dateTime.time();
        m_alarms.push_back({dateTime, repeatTime,
                            settings.value("mediaPath").toString(),
                            settings.value("repeatDaily", false).toBool(), false,
                            settings.value("sound", true).toBool()});
    }
    settings.endArray();

    sortAlarms();
    if (invalidData) saveAlarms();
    updateAlarmList();
    updateStatus();
}

void SchedulerWindow::saveAlarms() const {
    QSettings settings;
    settings.beginWriteArray(kAlarmSettingsKey, static_cast<int>(m_alarms.size()));
    for (int i = 0; i < static_cast<int>(m_alarms.size()); ++i) {
        settings.setArrayIndex(i);
        settings.setValue("dateTime", m_alarms[i].dateTime);
        settings.setValue("repeatTime", m_alarms[i].repeatTime);
        settings.setValue("mediaPath", m_alarms[i].mediaPath);
        settings.setValue("repeatDaily", m_alarms[i].repeatDaily);
        settings.setValue("sound", m_alarms[i].sound);
    }
    settings.endArray();
    settings.sync();
    if (settings.status() != QSettings::NoError) {
        qWarning() << "Không thể lưu lịch hẹn:" << settings.status();
    }
}

void SchedulerWindow::sortAlarms() {
    std::stable_sort(m_alarms.begin(), m_alarms.end(),
                     [](const Alarm& lhs, const Alarm& rhs) {
                         return lhs.dateTime < rhs.dateTime;
                     });
}

bool SchedulerWindow::advanceDailyAlarm(Alarm& alarm, const QDateTime& now) {
    QDate targetDate = alarm.dateTime.date();
    const qint64 elapsedDays = targetDate.daysTo(now.date());
    if (elapsedDays > 0) targetDate = targetDate.addDays(elapsedDays);

    auto occurrenceOn = [&alarm](const QDate& date) {
        QDateTime occurrence = alarm.dateTime;
        occurrence.setDate(date);
        occurrence.setTime(alarm.repeatTime);
        return occurrence;
    };

    QDateTime next = occurrenceOn(targetDate);
    if (!next.isValid()) next = alarm.dateTime.addDays(std::max<qint64>(1, elapsedDays));

    if (next <= now) {
        targetDate = targetDate.addDays(1);
        next = occurrenceOn(targetDate);
        if (!next.isValid()) next = alarm.dateTime.addDays(std::max<qint64>(1, elapsedDays + 1));
    }

    if (!next.isValid() || next <= now) return false;
    alarm.dateTime = next;
    return true;
}

void SchedulerWindow::updateAlarmList() {
    m_alarmList->clear();
    for (const auto& alarm : m_alarms) {
        QString text = alarm.dateTime.toString("dd/MM/yyyy  HH:mm:ss");
        if (alarm.repeatDaily) text += "  (hàng ngày)";
        text += "  •  " + mediaLabel(alarm.mediaPath);
        if (!alarm.sound) text += "  🔇";
        m_alarmList->addItem(text);
    }
}

void SchedulerWindow::refreshCountdown() {
    if (!m_alarms.empty()) updateStatus();
}

void SchedulerWindow::updateStatus() {
    QDateTime next;
    for (const auto& a : m_alarms) {
        if (!next.isValid() || a.dateTime < next) next = a.dateTime;
    }
    if (next.isValid())
    {
        const qint64 secs = std::max<qint64>(0, QDateTime::currentDateTime().secsTo(next));
        const QString remaining = QString("%1:%2:%3")
            .arg(secs / 3600, 2, 10, QChar('0'))
            .arg(secs / 60 % 60, 2, 10, QChar('0'))
            .arg(secs % 60, 2, 10, QChar('0'));
        m_statusLabel->setText("Lịch tiếp theo: " + next.toString("dd/MM/yyyy  HH:mm:ss")
                               + "  (còn " + remaining + ")");
    }
    else
        m_statusLabel->setText("Chưa có lịch hẹn nào.");
}

QString SchedulerWindow::mediaLabel(const QString& mediaPath) const {
    if (mediaPath.trimmed().isEmpty()) return QStringLiteral("GIF mặc định");
    const QFileInfo info(mediaPath);
    return info.fileName().isEmpty() ? mediaPath : info.fileName();
}

void SchedulerWindow::triggerCat(int dueCount, const QString& mediaPath, bool sound) {
    m_catWindow->showCat(mediaPath, sound);
    const QString message = dueCount == 1
        ? QStringLiteral("Đến giờ: %1").arg(mediaLabel(mediaPath))
        : QStringLiteral("%1 lịch hẹn vừa đến giờ!").arg(dueCount);
    emit alarmTriggered(message);
}

void SchedulerWindow::closeEvent(QCloseEvent* event) {
    if (m_closeToTrayEnabled) {
        hide();
        event->ignore();
        return;
    }
    QMainWindow::closeEvent(event);
}
