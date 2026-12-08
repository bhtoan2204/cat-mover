#include "scheduler_window.h"
#include "cat_window.h"
#include "cat_art.h"
#include "settings_dialog.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <memory>
#include <QBuffer>
#include <QCryptographicHash>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QImageReader>
#include <QMimeData>
#include <QMovie>
#include <QRegularExpression>
#include <QUrl>
#include <QFrame>
#include <QScrollArea>
#include <QGuiApplication>
#include <QScreen>
#include <QGraphicsDropShadowEffect>
#include <QIcon>
#include <QStandardPaths>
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
    {   // keep the window inside the available screen area (small / changed monitors)
        const QScreen* scr = screen() ? screen() : QGuiApplication::primaryScreen();
        if (scr) {
            const QRect av = scr->availableGeometry();
            resize(qMin(width(), av.width() - 20), qMin(height(), av.height() - 60));
            if (!av.intersects(frameGeometry())) move(av.topLeft() + QPoint(20, 20));
        }
    }

    connect(m_catWindow, &CatWindow::snoozeRequested, this,
            [this](const QString& media, bool sound, const QString& label, int minutes) {
        const QDateTime when = QDateTime::currentDateTime().addSecs(minutes * 60);
        m_alarms.push_back({when, when.time(), media, false, false, sound, label});
        sortAlarms();
        saveAlarms();
        updateAlarmList();
        updateStatus();
    });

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

namespace {
const char* kStyleSheet = R"(
QMainWindow, QDialog, QWidget#root, QWidget#buttonBar { background: #FFF5F9; }
QScrollArea#mainScroll, QScrollArea#settingsScroll { background: #FFF5F9; border: none; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: #FFC2DA; border-radius: 4px; min-height: 30px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
QComboBox { background: #FFF8FB; border: 1.5px solid #FFD0E2; border-radius: 12px; padding: 7px 12px; color: #5B3A4B; }
QComboBox:hover, QComboBox:focus { border-color: #FF6FA5; }
QComboBox::drop-down { border: none; width: 26px; }
QComboBox::down-arrow { image: url(:/arrow-down.png); width: 14px; height: 14px; }
QComboBox QAbstractItemView { background: white; color: #5B3A4B; border: 1px solid #FFD0E2;
  selection-background-color: #FFD6E7; selection-color: #8E2A57; outline: 0; }
QSlider::groove:horizontal { height: 6px; background: #FFD6E7; border-radius: 3px; }
QSlider::sub-page:horizontal { background: #FF7EB6; border-radius: 3px; }
QSlider::handle:horizontal { width: 18px; height: 18px; margin: -6px 0; border-radius: 9px; background: white; border: 2px solid #FF7EB6; }
QWidget { font-family: "Segoe UI", "Noto Sans", "Inter", "Helvetica Neue", sans-serif; font-size: 14px; color: #5B3A4B; }
QFrame#header { border-radius: 24px;
  background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #FF9EC7, stop:1 #B9A6FF); }
QFrame#header QLabel { background: transparent; color: white; }
QPushButton#headerBtn { background: rgba(255,255,255,70); color: white; border: 1px solid rgba(255,255,255,140); }
QPushButton#headerBtn:hover { background: rgba(255,255,255,120); }
QLabel#appTitle { font-size: 26px; font-weight: 800; }
QLabel#appSubtitle { font-size: 13px; }
QFrame#card { background: white; border-radius: 22px; border: 1px solid #FFE0EC; }
QFrame#card QLabel#cardTitle { font-size: 16px; font-weight: 700; color: #D6336C; background: transparent; }
QLineEdit, QDateTimeEdit, QTimeEdit { background: #FFF8FB; border: 1.5px solid #FFD0E2; border-radius: 12px;
  padding: 8px 12px; selection-background-color: #FF8FB8; }
QDateTimeEdit::drop-down, QTimeEdit::drop-down { border: none; width: 28px; subcontrol-origin: padding; subcontrol-position: center right; }
QDateTimeEdit::down-arrow { image: url(:/arrow-down.png); width: 14px; height: 14px; }
QTimeEdit::up-button, QTimeEdit::down-button { width: 0; border: none; }
QLineEdit:focus, QDateTimeEdit:focus, QTimeEdit:focus { border-color: #FF6FA5; }
QTabWidget::pane { border: none; top: 4px; }
QTabBar::tab { background: #FFE8F1; color: #B05B7E; padding: 9px 18px; border-radius: 14px; margin-right: 8px; font-weight: 600; }
QTabBar::tab:selected { background: #FF7EB6; color: white; }
QTabBar::tab:hover:!selected { background: #FFD6E7; }
QPushButton { border: none; border-radius: 12px; padding: 9px 14px; font-weight: 600; background: #FFE8F1; color: #C2417A; }
QPushButton:hover { background: #FFD6E7; }
QPushButton#primary { padding: 13px; font-size: 15px; font-weight: 700; color: white;
  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #FF7EB6, stop:1 #FF9A8B); }
QPushButton#primary:hover { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #F2609F, stop:1 #FF8575); }
QPushButton#danger { background: #FFEDEE; color: #D9435A; }
QPushButton#danger:hover { background: #FFD9DD; }
QListWidget { border: none; background: transparent; outline: 0; }
QListWidget::item { background: #FFF3F8; border-radius: 12px; padding: 10px 12px; margin: 3px 0; }
QListWidget::item:selected { background: #FFD6E7; color: #8E2A57; }
QCheckBox { spacing: 8px; background: transparent; }
QCheckBox::indicator { width: 18px; height: 18px; border-radius: 6px; border: 2px solid #FFB3D0; background: white; }
QCheckBox::indicator:checked { background: #FF7EB6; border-color: #FF7EB6; }
QLabel#status { color: #A07890; background: transparent; }
)";

QFrame* makeCard(const QString& title, QWidget* parent, QVBoxLayout** inner) {
    auto* card = new QFrame(parent);
    card->setObjectName("card");
    auto* shadow = new QGraphicsDropShadowEffect(card);
    shadow->setBlurRadius(28);
    shadow->setOffset(0, 6);
    shadow->setColor(QColor(255, 126, 182, 60));
    card->setGraphicsEffect(shadow);
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 18);
    layout->setSpacing(10);
    auto* heading = new QLabel(title, card);
    heading->setObjectName("cardTitle");
    layout->addWidget(heading);
    *inner = layout;
    return card;
}

QString autostartFile() {
    return QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation))
        .filePath("autostart/cat-mover.desktop");
}

bool autostartSupported() {
#if defined(Q_OS_LINUX) || defined(Q_OS_WIN)
    return true;
#else
    return false;
#endif
}

bool autostartEnabled() {
#if defined(Q_OS_LINUX)
    return QFile::exists(autostartFile());
#elif defined(Q_OS_WIN)
    QSettings run("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run", QSettings::NativeFormat);
    return run.contains("CatMover");
#else
    return false;
#endif
}

void setAutostart(bool enabled) {
    const QString exe = QCoreApplication::applicationFilePath();
#if defined(Q_OS_LINUX)
    const QString path = autostartFile();
    if (!enabled) { QFile::remove(path); return; }
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        f.write(("[Desktop Entry]\nType=Application\nName=Cam\n""Comment=Hẹn giờ cùng mèo\nExec=\"" + exe + "\" --background\n""Icon=cat-mover\nX-GNOME-Autostart-enabled=true\n").toUtf8());
    }
#elif defined(Q_OS_WIN)
    QSettings run("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run", QSettings::NativeFormat);
    if (enabled) run.setValue("CatMover", "\"" + QDir::toNativeSeparators(exe) + "\" --background");
    else run.remove("CatMover");
#else
    Q_UNUSED(enabled); Q_UNUSED(exe);
#endif
}
}  // namespace

void SchedulerWindow::setupUI() {
    setWindowTitle("Cam — Hẹn giờ cùng mèo");
    setWindowIcon(QIcon(CatArt::icon(256)));
    setMinimumSize(340, 360);
    setStyleSheet(kStyleSheet);
    setAcceptDrops(true);

    auto* central = new QWidget(this);
    central->setObjectName("root");
    auto* scroll = new QScrollArea(this);
    scroll->setObjectName("mainScroll");
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(central);
    setCentralWidget(scroll);

    auto* mainLayout = new QVBoxLayout(central);
    mainLayout->setSpacing(14);
    mainLayout->setContentsMargins(18, 18, 18, 14);

    // ── Header ─────────────────────────────────────────────────────────────
    auto* header = new QFrame(central);
    header->setObjectName("header");
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(20, 14, 20, 14);
    auto* logo = new QLabel(header);
    logo->setPixmap(CatArt::icon(72));
    headerLayout->addWidget(logo);
    auto* titles = new QVBoxLayout();
    auto* title = new QLabel("Cam", header);
    title->setObjectName("appTitle");
    auto* subtitle = new QLabel(QString::fromUtf8("Nghỉ 5 phút, uống miếng nước, mèo nhắc bạn nhé"), header);
    subtitle->setObjectName("appSubtitle");
    subtitle->setWordWrap(true);
    titles->addWidget(title);
    titles->addWidget(subtitle);
    headerLayout->addLayout(titles, 1);
    auto* settingsBtn = new QPushButton(QString::fromUtf8("Tuỳ chỉnh"), header);
    settingsBtn->setObjectName("headerBtn");
    settingsBtn->setCursor(Qt::PointingHandCursor);
    connect(settingsBtn, &QPushButton::clicked, this, &SchedulerWindow::openSettings);
    headerLayout->addWidget(settingsBtn);
    mainLayout->addWidget(header);

    // ── New alarm card ─────────────────────────────────────────────────────
    QVBoxLayout* schedLayout = nullptr;
    mainLayout->addWidget(makeCard(QString::fromUtf8("Hẹn giờ mới"), central, &schedLayout));
    QWidget* schedGroup = schedLayout->parentWidget();

    m_labelEdit = new QLineEdit(schedGroup);
    m_labelEdit->setPlaceholderText(QString::fromUtf8("Nhắc mình điều gì? (mặc định: uống ngụm nước)"));
    m_labelEdit->setMaxLength(60);
    schedLayout->addWidget(m_labelEdit);

    m_modeTabs = new QTabWidget(schedGroup);

    auto* fixedPage = new QWidget(m_modeTabs);
    auto* fixedLayout = new QVBoxLayout(fixedPage);
    fixedLayout->setContentsMargins(0, 8, 0, 0);
    m_dtEdit = new QDateTimeEdit(QDateTime::currentDateTime().addSecs(60), fixedPage);
    m_dtEdit->setDisplayFormat("dd/MM/yyyy  HH:mm:ss");
    m_dtEdit->setCalendarPopup(true);
    m_dtEdit->setMinimumDateTime(QDateTime::currentDateTime());
    fixedLayout->addWidget(m_dtEdit);
    m_modeTabs->addTab(fixedPage, QString::fromUtf8("Giờ cố định"));

    auto* countdownPage = new QWidget(m_modeTabs);
    auto* countdownLayout = new QVBoxLayout(countdownPage);
    countdownLayout->setContentsMargins(0, 8, 0, 0);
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
    m_modeTabs->addTab(countdownPage, QString::fromUtf8("Đếm ngược"));
    schedLayout->addWidget(m_modeTabs);

    m_repeatCheck = new QCheckBox("Lặp lại hàng ngày", schedGroup);
    schedLayout->addWidget(m_repeatCheck);
    connect(m_modeTabs, &QTabWidget::currentChanged, this, [this](int index) {
        // Repeating only makes sense for a fixed time of day.
        m_repeatCheck->setEnabled(index == 0);
        if (index != 0) m_repeatCheck->setChecked(false);
    });
    // Size the tab area to the current page only (no blank gap under the short page).
    connect(m_modeTabs, &QTabWidget::currentChanged, this, [this](int index) {
        for (int i = 0; i < m_modeTabs->count(); ++i) {
            m_modeTabs->widget(i)->setSizePolicy(QSizePolicy::Ignored,
                i == index ? QSizePolicy::Preferred : QSizePolicy::Ignored);
        }
        m_modeTabs->updateGeometry();
    });
    m_modeTabs->widget(1)->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    m_modeTabs->setCurrentIndex(1);   // countdown (default 5 minutes) is the common case

    m_soundCheck = new QCheckBox(QString::fromUtf8("Mèo kêu meo meo khi đến giờ"), schedGroup);
    m_soundCheck->setChecked(true);
    schedLayout->addWidget(m_soundCheck);

    auto* mediaLayout = new QHBoxLayout();
    m_preview = new QLabel(schedGroup);
    m_preview->setFixedSize(56, 56);
    m_preview->setAlignment(Qt::AlignCenter);
    m_preview->setStyleSheet("QLabel { background:#FFF8FB; border:1.5px dashed #FFB3D0; border-radius:12px; color:#C58AA5; }");
    m_preview->setText("GIF");
    m_preview->setToolTip("Kéo thả ảnh/GIF vào cửa sổ để thay mèo");
    mediaLayout->addWidget(m_preview);
    m_previewMovie = new QMovie(this);
    m_mediaEdit = new QLineEdit(schedGroup);
    m_mediaEdit->setReadOnly(true);
    m_mediaEdit->setPlaceholderText("Mèo thật (mặc định)");
    mediaLayout->addWidget(m_mediaEdit, 1);

    auto* chooseMediaBtn = new QPushButton("Chọn ảnh/GIF", schedGroup);
    connect(chooseMediaBtn, &QPushButton::clicked, this, &SchedulerWindow::chooseMedia);
    mediaLayout->addWidget(chooseMediaBtn);

    auto* clearMediaBtn = new QPushButton("Mặc định", schedGroup);
    connect(clearMediaBtn, &QPushButton::clicked, this, &SchedulerWindow::clearMedia);
    mediaLayout->addWidget(clearMediaBtn);
    schedLayout->addLayout(mediaLayout);

    auto* urlLayout = new QHBoxLayout();
    m_urlEdit = new QLineEdit(schedGroup);
    m_urlEdit->setPlaceholderText(QString::fromUtf8("Hoặc dán link ảnh/GIF từ web (https://...)"));
    m_urlEdit->setClearButtonEnabled(true);
    urlLayout->addWidget(m_urlEdit, 1);
    m_urlButton = new QPushButton(QString::fromUtf8("Tải link"), schedGroup);
    urlLayout->addWidget(m_urlButton);
    schedLayout->addLayout(urlLayout);
    auto startDownload = [this]() { downloadMedia(QUrl::fromUserInput(m_urlEdit->text().trimmed())); };
    connect(m_urlButton, &QPushButton::clicked, this, startDownload);
    connect(m_urlEdit, &QLineEdit::returnPressed, this, startDownload);

    auto* addBtn = new QPushButton(QString::fromUtf8("+  Thêm lịch hẹn"), schedGroup);
    addBtn->setObjectName("primary");
    addBtn->setCursor(Qt::PointingHandCursor);
    connect(addBtn, &QPushButton::clicked, this, &SchedulerWindow::addAlarm);
    schedLayout->addWidget(addBtn);

    // ── Alarm list card ────────────────────────────────────────────────────
    QVBoxLayout* listLayout = nullptr;
    mainLayout->addWidget(makeCard(QString::fromUtf8("Lịch hẹn đã đặt"), central, &listLayout), 1);
    QWidget* listGroup = listLayout->parentWidget();

    m_alarmList = new QListWidget(listGroup);
    m_alarmList->setMinimumHeight(130);
    listLayout->addWidget(m_alarmList, 1);

    auto* listButtons = new QHBoxLayout();
    auto* removeBtn = new QPushButton(QString::fromUtf8("✕  Xóa lịch đã chọn"), listGroup);
    removeBtn->setObjectName("danger");
    connect(removeBtn, &QPushButton::clicked, this, &SchedulerWindow::removeAlarm);
    listButtons->addWidget(removeBtn, 1);
    auto* testBtn = new QPushButton(QString::fromUtf8("Thử gọi mèo"), listGroup);
    connect(testBtn, &QPushButton::clicked, this, [this]() {
        triggerCat(1, m_mediaEdit->text().trimmed(), m_soundCheck->isChecked(), m_labelEdit->text().trimmed());
    });
    listButtons->addWidget(testBtn, 1);
    listLayout->addLayout(listButtons);

    // ── Footer ─────────────────────────────────────────────────────────────
    m_statusLabel = new QLabel("Chưa có lịch hẹn nào.", central);
    m_statusLabel->setObjectName("status");
    mainLayout->addWidget(m_statusLabel);

    if (autostartSupported()) {
        auto* autoStart = new QCheckBox(QString::fromUtf8("Tự chạy ngầm khi bật máy"), central);
        autoStart->setChecked(autostartEnabled());
        connect(autoStart, &QCheckBox::toggled, this, [](bool on) { setAutostart(on); });
        mainLayout->addWidget(autoStart);
    }
    updatePreview();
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
                        m_soundCheck->isChecked(), m_labelEdit->text().trimmed()});
    sortAlarms();
    saveAlarms();
    updateAlarmList();
    updateStatus();

    m_dtEdit->setMinimumDateTime(now);
    m_dtEdit->setDateTime(now.addSecs(60));
    clearMedia();
    m_labelEdit->clear();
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
    if (!path.isEmpty()) importMedia(path);
}

void SchedulerWindow::clearMedia() {
    m_mediaEdit->clear();
    updatePreview();
}

bool SchedulerWindow::importMedia(const QString& sourcePath) {
    constexpr qint64 kMaxMediaBytes = 50LL * 1024 * 1024;
    const QFileInfo info(sourcePath);
    if (!info.isFile() || !QImageReader(sourcePath).canRead()) {
        QMessageBox::warning(this, "Lỗi", "File này không phải ảnh hoặc GIF hợp lệ.");
        return false;
    }
    if (info.size() > kMaxMediaBytes) {
        QMessageBox::warning(this, "Lỗi", "File quá lớn (tối đa 50 MB).");
        return false;
    }
    QFile source(sourcePath);
    if (!source.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Lỗi", "Không đọc được file đã chọn.");
        return false;
    }
    return importMediaBytes(source.readAll(), info.fileName());
}

bool SchedulerWindow::importMediaBytes(const QByteArray& data, const QString& suggestedName) {
    QBuffer buffer;
    buffer.setData(data);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer);
    const QByteArray format = reader.format();
    if (!reader.canRead() || format.isEmpty()) {
        QMessageBox::warning(this, "Lỗi", "Nội dung này không phải ảnh hoặc GIF hợp lệ.");
        return false;
    }

    // Name the copy "<hash>_<name>.<ext>" (extension from the real image format).
    QString name = QFileInfo(suggestedName).fileName();
    if (name.isEmpty()) name = "web-image";
    if (QFileInfo(name).suffix().compare(QString::fromLatin1(format), Qt::CaseInsensitive) != 0) {
        name = QFileInfo(name).completeBaseName() + "." + QString::fromLatin1(format).toLower();
    }
    const QString hash = QString::fromLatin1(
        QCryptographicHash::hash(data, QCryptographicHash::Sha1).toHex().left(8));

    // Keep our own copy so the alarm still works if the original is moved or deleted.
    const QString dirPath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/media";
    QDir().mkpath(dirPath);
    const QString target = dirPath + "/" + hash + "_" + name;
    if (!QFileInfo::exists(target)) {
        QFile out(target);
        if (!out.open(QIODevice::WriteOnly) || out.write(data) != data.size()) {
            QMessageBox::warning(this, "Lỗi", "Không lưu được bản sao của file.");
            return false;
        }
    }
    m_mediaEdit->setText(target);
    updatePreview();
    return true;
}

void SchedulerWindow::setDownloadBusy(bool busy) {
    m_urlButton->setEnabled(!busy);
    m_urlEdit->setEnabled(!busy);
    m_urlButton->setText(busy ? QString::fromUtf8("Đang tải...") : QString::fromUtf8("Tải link"));
}

void SchedulerWindow::downloadMedia(const QUrl& url) {
    constexpr qint64 kMaxMediaBytes = 50LL * 1024 * 1024;
    const QString scheme = url.scheme().toLower();
    if (!url.isValid() || (scheme != "http" && scheme != "https")) {
        QMessageBox::warning(this, "Lỗi", "Link không hợp lệ. Hãy dán link bắt đầu bằng http:// hoặc https://");
        return;
    }
    if (m_download) return;   // one download at a time
    if (!m_nam) m_nam = new QNetworkAccessManager(this);

    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(30000);
    request.setHeader(QNetworkRequest::UserAgentHeader, "Cam/1.2 (desktop cat alarm)");
    m_download = m_nam->get(request);
    setDownloadBusy(true);

    QNetworkReply* reply = m_download;
    auto tooBig = std::make_shared<bool>(false);
    connect(reply, &QNetworkReply::downloadProgress, this, [reply, tooBig](qint64 got, qint64 total) {
        if (got > kMaxMediaBytes || total > kMaxMediaBytes) {
            *tooBig = true;
            reply->abort();
        }
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, tooBig, url]() {
        m_download = nullptr;
        setDownloadBusy(false);
        reply->deleteLater();
        if (*tooBig) {
            QMessageBox::warning(this, "Lỗi", "Ảnh quá lớn (tối đa 50 MB).");
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            QMessageBox::warning(this, "Lỗi", "Không tải được link: " + reply->errorString());
            return;
        }
        if (importMediaBytes(reply->readAll(), url.fileName())) m_urlEdit->clear();
    });
}

void SchedulerWindow::openSettings() {
    if (m_settingsDialog) {
        m_settingsDialog->raise();
        m_settingsDialog->activateWindow();
        return;
    }
    m_settingsDialog = new SettingsDialog(this);
    m_settingsDialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(m_settingsDialog, &QObject::destroyed, this, [this]() { m_settingsDialog = nullptr; });
    // Non-modal on purpose: the full-screen preview must stay clickable.
    connect(m_settingsDialog, &SettingsDialog::previewRequested, this, [this]() {
        triggerCat(1, QString(), true, QString());
    });
    m_settingsDialog->show();
}

void SchedulerWindow::updatePreview() {
    m_previewMovie->stop();
    m_preview->setMovie(nullptr);
    m_preview->clear();
    const QString path = m_mediaEdit->text().trimmed();
    if (path.isEmpty() || !QFileInfo::exists(path)) {
        m_preview->setPixmap(CatArt::icon(52));
        return;
    }
    const QSize size = QImageReader(path).size().scaled(52, 52, Qt::KeepAspectRatio);
    if (path.endsWith(".gif", Qt::CaseInsensitive)) {
        m_previewMovie->setFileName(path);
        if (m_previewMovie->isValid()) {
            if (size.isValid()) m_previewMovie->setScaledSize(size);
            m_preview->setMovie(m_previewMovie);
            m_previewMovie->start();
            return;
        }
    }
    QPixmap pix(path);
    if (!pix.isNull()) m_preview->setPixmap(pix.scaled(52, 52, Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void SchedulerWindow::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) event->acceptProposedAction();
}

void SchedulerWindow::dropEvent(QDropEvent* event) {
    for (const QUrl& url : event->mimeData()->urls()) {
        if (url.isLocalFile()) {
            if (importMedia(url.toLocalFile())) { event->acceptProposedAction(); return; }
        } else if (url.scheme().startsWith("http")) {
            downloadMedia(url);   // dragged a link out of a browser
            event->acceptProposedAction();
            return;
        }
    }
}

void SchedulerWindow::checkAlarms() {
    QDateTime now = QDateTime::currentDateTime();
    bool dirty = false;
    int dueCount = 0;
    QString dueMediaPath;
    bool dueSound = false;
    QString dueLabel;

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
            if (dueLabel.isEmpty()) dueLabel = alarm.label;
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

    if (dueCount > 0) triggerCat(dueCount, dueMediaPath, dueSound, dueLabel);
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
                            settings.value("sound", true).toBool(),
                            settings.value("label").toString()});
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
        settings.setValue("label", m_alarms[i].label);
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
        QString text;
        if (!alarm.label.isEmpty()) text = alarm.label + "\n";
        text += alarm.dateTime.toString("dd/MM/yyyy  HH:mm:ss");
        if (alarm.repeatDaily) text += "(hàng ngày)";
        text += "•  " + mediaLabel(alarm.mediaPath);
        if (!alarm.sound) text += "🔇";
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
                               + "(còn " + remaining +")");
    }
    else
        m_statusLabel->setText("Chưa có lịch hẹn nào.");
}

QString SchedulerWindow::mediaLabel(const QString& mediaPath) const {
    if (mediaPath.trimmed().isEmpty()) return QStringLiteral("Mèo thật");
    const QFileInfo info(mediaPath);
    static const QRegularExpression hashPrefix("^[0-9a-f]{8}_");
    const QString name = QString(info.fileName()).remove(hashPrefix);
    return name.isEmpty() ? mediaPath : name;
}

void SchedulerWindow::triggerCat(int dueCount, const QString& mediaPath, bool sound, const QString& label) {
    m_catWindow->showCat(mediaPath, sound, dueCount == 1 ? label : QString());
    const QString message = dueCount == 1
        ? (!label.isEmpty() ? QStringLiteral("Đến giờ: %1").arg(label)
           : !mediaPath.isEmpty() ? QStringLiteral("Đến giờ: %1").arg(mediaLabel(mediaPath))
           : QStringLiteral("Nghỉ 5 phút, uống miếng nước nhé!"))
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
