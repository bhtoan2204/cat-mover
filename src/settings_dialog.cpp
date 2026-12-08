#include "settings_dialog.h"
#include "cat_art.h"
#include "meow_player.h"
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QSlider>
#include <QStandardPaths>
#include <QVBoxLayout>

// Live preview of the sign with the current style.
class SignPreview : public QWidget {
public:
    explicit SignPreview(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(110);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }
    void setConfig(const AppSettings& cfg) { m_cfg = cfg; update(); }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        // checker-ish neutral backdrop so light/dark signs are both visible
        p.fillRect(rect(), QColor("#8FA3B5"));
        const QRectF board(rect().adjusted(14, 12, -14, -16));
        CatArt::drawSign(p, board, m_cfg.signTitle, m_cfg.signSubtitle, m_cfg.signStyle());
    }

private:
    AppSettings m_cfg = AppSettings::defaults();
};

namespace {
QFrame* makeCard(const QString& title, QVBoxLayout** inner, QWidget* parent) {
    auto* card = new QFrame(parent);
    card->setObjectName("card");
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 16);
    layout->setSpacing(8);
    auto* heading = new QLabel(title, card);
    heading->setObjectName("cardTitle");
    layout->addWidget(heading);
    *inner = layout;
    return card;
}

QHBoxLayout* labeled(const QString& text, QWidget* w, QWidget* parent) {
    auto* row = new QHBoxLayout();
    auto* label = new QLabel(text, parent);
    label->setMinimumWidth(92);
    row->addWidget(label);
    row->addWidget(w, 1);
    return row;
}

void setSwatch(QPushButton* b, const QColor& c) {
    b->setStyleSheet(QStringLiteral(
        "QPushButton { background:%1; border:2px solid #FFB3D0; border-radius:10px; min-height:26px; }"
        "QPushButton:hover { border-color:#FF6FA5; }").arg(c.name()));
    b->setToolTip(c.name());
}
}  // namespace

SettingsDialog::SettingsDialog(QWidget* parent)
    : QDialog(parent), m_cfg(AppSettings::load()) {
    setWindowTitle(QString::fromUtf8("Cam — Tuỳ chỉnh"));
    setMinimumWidth(500);
    m_player = new MeowPlayer(this);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 12);
    root->setSpacing(12);

    // ── Sign look ──────────────────────────────────────────────────────────
    QVBoxLayout* look = nullptr;
    root->addWidget(makeCard(QString::fromUtf8("Bảng chữ"), &look, this));
    QWidget* lookParent = look->parentWidget();
    m_preview = new SignPreview(lookParent);
    look->addWidget(m_preview);

    m_titleEdit = new QLineEdit(lookParent);
    m_titleEdit->setMaxLength(40);
    look->addLayout(labeled(QString::fromUtf8("Tiêu đề"), m_titleEdit, lookParent));
    m_subtitleEdit = new QLineEdit(lookParent);
    m_subtitleEdit->setMaxLength(80);
    look->addLayout(labeled(QString::fromUtf8("Dòng phụ"), m_subtitleEdit, lookParent));

    m_systemFont = new QCheckBox(QString::fromUtf8("Dùng font mặc định của hệ thống"), lookParent);
    look->addWidget(m_systemFont);
    m_fontBox = new QFontComboBox(lookParent);
    m_boldCheck = new QCheckBox(QString::fromUtf8("In đậm"), lookParent);
    auto* fontRow = new QHBoxLayout();
    auto* fontLabel = new QLabel(QString::fromUtf8("Font chữ"), lookParent);
    fontLabel->setMinimumWidth(92);
    fontRow->addWidget(fontLabel);
    fontRow->addWidget(m_fontBox, 1);
    fontRow->addWidget(m_boldCheck);
    look->addLayout(fontRow);

    m_presetBox = new QComboBox(lookParent);
    m_presetBox->addItems(AppSettings::presetNames());
    look->addLayout(labeled(QString::fromUtf8("Bộ màu"), m_presetBox, lookParent));

    auto* colorRow = new QHBoxLayout();
    const struct { QPushButton** btn; const char* name; QColor AppSettings::*member; } colors[] = {
        {&m_titleColorBtn, "Tiêu đề", &AppSettings::titleColor},
        {&m_subtitleColorBtn, "Dòng phụ", &AppSettings::subtitleColor},
        {&m_backgroundColorBtn, "Nền bảng", &AppSettings::backgroundColor},
        {&m_accentColorBtn, "Viền/giọt nước", &AppSettings::accentColor},
    };
    for (const auto& c : colors) {
        auto* col = new QVBoxLayout();
        *c.btn = new QPushButton(lookParent);
        (*c.btn)->setCursor(Qt::PointingHandCursor);
        auto* cap = new QLabel(QString::fromUtf8(c.name), lookParent);
        cap->setAlignment(Qt::AlignCenter);
        cap->setStyleSheet("QLabel { font-size:11px; color:#A07890; }");
        col->addWidget(*c.btn);
        col->addWidget(cap);
        colorRow->addLayout(col);
        const auto member = c.member;
        const QString title = QString::fromUtf8(c.name);
        connect(*c.btn, &QPushButton::clicked, this, [this, member, title]() { pickColor(member, title); });
    }
    look->addLayout(colorRow);

    m_cornerBox = new QComboBox(lookParent);
    m_cornerBox->addItems({QString::fromUtf8("Vuông"), QString::fromUtf8("Bo vừa"), QString::fromUtf8("Bo tròn")});
    look->addLayout(labeled(QString::fromUtf8("Kiểu góc"), m_cornerBox, lookParent));

    // ── Size ───────────────────────────────────────────────────────────────
    QVBoxLayout* size = nullptr;
    root->addWidget(makeCard(QString::fromUtf8("Kích thước mèo"), &size, this));
    QWidget* sizeParent = size->parentWidget();
    m_sizeSlider = new QSlider(Qt::Horizontal, sizeParent);
    m_sizeSlider->setRange(40, 140);
    m_sizeLabel = new QLabel(sizeParent);
    m_sizeLabel->setMinimumWidth(48);
    auto* sizeRow = new QHBoxLayout();
    sizeRow->addWidget(m_sizeSlider, 1);
    sizeRow->addWidget(m_sizeLabel);
    size->addLayout(sizeRow);

    // ── Audio ──────────────────────────────────────────────────────────────
    QVBoxLayout* audio = nullptr;
    root->addWidget(makeCard(QString::fromUtf8("Âm thanh"), &audio, this));
    QWidget* audioParent = audio->parentWidget();
    m_volumeSlider = new QSlider(Qt::Horizontal, audioParent);
    m_volumeSlider->setRange(0, 100);
    m_volumeLabel = new QLabel(audioParent);
    m_volumeLabel->setMinimumWidth(48);
    auto* testBtn = new QPushButton(QString::fromUtf8("Nghe thử"), audioParent);
    auto* volRow = new QHBoxLayout();
    volRow->addWidget(new QLabel(QString::fromUtf8("Âm lượng"), audioParent));
    volRow->addWidget(m_volumeSlider, 1);
    volRow->addWidget(m_volumeLabel);
    volRow->addWidget(testBtn);
    audio->addLayout(volRow);

    m_soundEdit = new QLineEdit(audioParent);
    m_soundEdit->setReadOnly(true);
    m_soundEdit->setPlaceholderText(QString::fromUtf8("Tiếng meo thật (mặc định)"));
    auto* soundRow = new QHBoxLayout();
    soundRow->addWidget(m_soundEdit, 1);
    auto* chooseSound = new QPushButton(QString::fromUtf8("Chọn file WAV"), audioParent);
    auto* defaultSound = new QPushButton(QString::fromUtf8("Mặc định"), audioParent);
    soundRow->addWidget(chooseSound);
    soundRow->addWidget(defaultSound);
    audio->addLayout(soundRow);
    auto* hint = new QLabel(QString::fromUtf8("Chỉ hỗ trợ file WAV 16-bit PCM."), audioParent);
    hint->setObjectName("status");
    audio->addWidget(hint);

    // ── Buttons ────────────────────────────────────────────────────────────
    auto* buttons = new QHBoxLayout();
    auto* reset = new QPushButton(QString::fromUtf8("Khôi phục mặc định"), this);
    reset->setObjectName("danger");
    auto* preview = new QPushButton(QString::fromUtf8("Xem thử trên màn hình"), this);
    auto* close = new QPushButton(QString::fromUtf8("Xong"), this);
    close->setObjectName("primary");
    buttons->addWidget(reset);
    buttons->addStretch(1);
    buttons->addWidget(preview);
    buttons->addWidget(close);
    root->addLayout(buttons);

    // ── Wiring ─────────────────────────────────────────────────────────────
    connect(m_titleEdit, &QLineEdit::textEdited, this, [this]() { changed(); });
    connect(m_subtitleEdit, &QLineEdit::textEdited, this, [this]() { changed(); });
    connect(m_systemFont, &QCheckBox::toggled, this, [this]() { changed(); });
    connect(m_fontBox, &QFontComboBox::currentFontChanged, this, [this]() { changed(); });
    connect(m_boldCheck, &QCheckBox::toggled, this, [this]() { changed(); });
    connect(m_cornerBox, &QComboBox::currentIndexChanged, this, [this]() { changed(); });
    connect(m_sizeSlider, &QSlider::valueChanged, this, [this]() { changed(); });
    connect(m_volumeSlider, &QSlider::valueChanged, this, [this]() { changed(); });
    connect(m_presetBox, &QComboBox::activated, this, [this](int index) {
        m_cfg.applyPreset(index);
        m_cfg.save();
        refreshSwatches();
        m_preview->setConfig(m_cfg);
    });
    connect(testBtn, &QPushButton::clicked, this, [this]() {
        m_player->configure(m_cfg.volumePercent, m_cfg.customSoundPath);
        m_player->play();
    });
    connect(chooseSound, &QPushButton::clicked, this, [this]() {
        const QString path = QFileDialog::getOpenFileName(
            this, QString::fromUtf8("Chọn file âm thanh"), QString(), "WAV (*.wav)");
        if (path.isEmpty()) return;
        const QString stored = importSound(this, path);
        if (stored.isEmpty()) return;
        m_cfg.customSoundPath = stored;
        m_cfg.save();
        m_soundEdit->setText(QFileInfo(stored).fileName());
    });
    connect(defaultSound, &QPushButton::clicked, this, [this]() {
        m_cfg.customSoundPath.clear();
        m_cfg.save();
        m_soundEdit->clear();
    });
    connect(reset, &QPushButton::clicked, this, [this]() {
        m_cfg = AppSettings::defaults();
        m_cfg.save();
        applyToControls();
    });
    connect(preview, &QPushButton::clicked, this, &SettingsDialog::previewRequested);
    connect(close, &QPushButton::clicked, this, &QDialog::accept);

    applyToControls();
}

void SettingsDialog::applyToControls() {
    m_loading = true;
    m_titleEdit->setText(m_cfg.signTitle);
    m_subtitleEdit->setText(m_cfg.signSubtitle);
    m_systemFont->setChecked(m_cfg.fontFamily.isEmpty());
    if (!m_cfg.fontFamily.isEmpty()) m_fontBox->setCurrentFont(QFont(m_cfg.fontFamily));
    m_fontBox->setEnabled(!m_cfg.fontFamily.isEmpty());
    m_boldCheck->setChecked(m_cfg.bold);
    m_presetBox->setCurrentIndex(m_cfg.preset);
    m_cornerBox->setCurrentIndex(m_cfg.corner);
    m_sizeSlider->setValue(m_cfg.catSizePercent);
    m_sizeLabel->setText(QString("%1%").arg(m_cfg.catSizePercent));
    m_volumeSlider->setValue(m_cfg.volumePercent);
    m_volumeLabel->setText(QString("%1%").arg(m_cfg.volumePercent));
    m_soundEdit->setText(m_cfg.customSoundPath.isEmpty() ? QString() : QFileInfo(m_cfg.customSoundPath).fileName());
    refreshSwatches();
    m_preview->setConfig(m_cfg);
    m_loading = false;
}

void SettingsDialog::refreshSwatches() {
    setSwatch(m_titleColorBtn, m_cfg.titleColor);
    setSwatch(m_subtitleColorBtn, m_cfg.subtitleColor);
    setSwatch(m_backgroundColorBtn, m_cfg.backgroundColor);
    setSwatch(m_accentColorBtn, m_cfg.accentColor);
}

void SettingsDialog::changed() {
    if (m_loading) return;
    m_cfg.signTitle = m_titleEdit->text().trimmed().isEmpty() ? AppSettings::defaults().signTitle
                                                              : m_titleEdit->text();
    m_cfg.signSubtitle = m_subtitleEdit->text();
    m_cfg.fontFamily = m_systemFont->isChecked() ? QString() : m_fontBox->currentFont().family();
    m_fontBox->setEnabled(!m_systemFont->isChecked());
    m_cfg.bold = m_boldCheck->isChecked();
    m_cfg.corner = m_cornerBox->currentIndex();
    m_cfg.catSizePercent = m_sizeSlider->value();
    m_cfg.volumePercent = m_volumeSlider->value();
    m_sizeLabel->setText(QString("%1%").arg(m_cfg.catSizePercent));
    m_volumeLabel->setText(QString("%1%").arg(m_cfg.volumePercent));
    m_cfg.save();
    m_preview->setConfig(m_cfg);
}

void SettingsDialog::pickColor(QColor AppSettings::*member, const QString& title) {
    const QColor chosen = QColorDialog::getColor(m_cfg.*member, this, title);
    if (!chosen.isValid()) return;
    m_cfg.*member = chosen;
    m_cfg.save();
    refreshSwatches();
    m_preview->setConfig(m_cfg);
}

QString SettingsDialog::importSound(QWidget* parent, const QString& path) {
    constexpr qint64 kMaxBytes = 10LL * 1024 * 1024;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly) || f.size() > kMaxBytes) {
        QMessageBox::warning(parent, "Lỗi", "Không đọc được file, hoặc file lớn hơn 10 MB.");
        return {};
    }
    const QByteArray data = f.readAll();
    if (MeowPlayer::scaleWav(data, 1.0).isEmpty()) {
        QMessageBox::warning(parent, "Lỗi", "File này không phải WAV 16-bit PCM.");
        return {};
    }
    const QString hash = QString::fromLatin1(
        QCryptographicHash::hash(data, QCryptographicHash::Sha1).toHex().left(8));
    const QString dirPath = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/sounds";
    QDir().mkpath(dirPath);
    const QString target = dirPath + "/" + hash + "_" + QFileInfo(path).fileName();
    if (!QFileInfo::exists(target)) {
        QFile out(target);
        if (!out.open(QIODevice::WriteOnly) || out.write(data) != data.size()) {
            QMessageBox::warning(parent, "Lỗi", "Không lưu được bản sao của file âm thanh.");
            return {};
        }
    }
    return target;
}
