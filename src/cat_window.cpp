#include "cat_window.h"
#include "cat_art.h"
#include "meow_player.h"
#include <QApplication>
#include <QCursor>
#include <QFileInfo>
#include <QKeyEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRandomGenerator>
#include <QScreen>
#include <algorithm>
#include <cmath>

namespace {
constexpr double kFirstMeowAt = 0.6;
constexpr double kIntroSeconds = 1.1;    // photo zooms in and fades in
constexpr double kSignAt = 1.5;          // sign slides up
constexpr double kButtonsAt = 2.3;
constexpr double kMeowEvery = 2.4;
constexpr double kMeowLength = 1.1;
constexpr int kAutoHideMs = 5 * 60 * 1000;
constexpr int kSnoozeMinutes = 5;
constexpr int kPhotoCount = 5;

double easeOutCubic(double x) { x = std::clamp(x, 0.0, 1.0); return 1 - std::pow(1 - x, 3); }
double easeOutBack(double x) {
    x = std::clamp(x, 0.0, 1.0);
    const double c1 = 1.70158, c3 = c1 + 1;
    return 1 + c3 * std::pow(x - 1, 3) + c1 * std::pow(x - 1, 2);
}

const char* kButtonStyle =
    "QPushButton { border:none; border-radius:22px; padding:14px 30px; font-size:20px; font-weight:700; }""QPushButton#done { background:#2D9CE6; color:white; }""QPushButton#done:hover { background:#1479C9; }""QPushButton#snooze { background:rgba(255,255,255,235); color:#1479C9; }""QPushButton#snooze:hover { background:white; }";
}  // namespace

CatWindow::CatWindow(QWidget* parent)
    : QWidget(parent, Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setFocusPolicy(Qt::StrongFocus);

    m_meow = new MeowPlayer(this);
    for (int i = 1; i <= kPhotoCount; ++i) {
        QPixmap px(QString(":/cats/cat%1.jpg").arg(i));
        if (!px.isNull()) m_photos.append(px);
    }

    m_movie = new QMovie(this);
    m_movie->setCacheMode(QMovie::CacheAll);
    connect(m_movie, &QMovie::frameChanged, this, [this]() { m_customPixmap = m_movie->currentPixmap(); });

    m_doneButton = new QPushButton(QString::fromUtf8("✓  Mình uống nước rồi!"), this);
    m_doneButton->setObjectName("done");
    m_snoozeButton = new QPushButton(QString::fromUtf8("Báo lại sau %1 phút").arg(kSnoozeMinutes), this);
    m_snoozeButton->setObjectName("snooze");
    for (auto* b : {m_doneButton, m_snoozeButton}) {
        b->setStyleSheet(kButtonStyle);
        b->setCursor(Qt::PointingHandCursor);
        b->hide();
    }
    connect(m_doneButton, &QPushButton::clicked, this, &CatWindow::dismiss);
    connect(m_snoozeButton, &QPushButton::clicked, this, [this]() {
        emit snoozeRequested(m_mediaPath, m_sound, m_label, kSnoozeMinutes);
        dismiss();
    });

    m_frameTimer = new QTimer(this);
    m_frameTimer->setTimerType(Qt::PreciseTimer);
    m_frameTimer->setInterval(20);
    connect(m_frameTimer, &QTimer::timeout, this, &CatWindow::tick);

    m_autoHideTimer = new QTimer(this);
    m_autoHideTimer->setSingleShot(true);
    connect(m_autoHideTimer, &QTimer::timeout, this, &CatWindow::dismiss);
}

bool CatWindow::loadCustomMedia(const QString& mediaPath) {
    m_movie->stop();
    m_customPixmap = QPixmap();
    m_hasCustom = false;
    const QString path = mediaPath.trimmed();
    if (path.isEmpty() || !QFileInfo::exists(path)) return false;

    if (path.endsWith(QStringLiteral(".gif"), Qt::CaseInsensitive)) {
        m_movie->setFileName(path);
        if (m_movie->isValid()) {
            m_movie->start();
            m_customPixmap = m_movie->currentPixmap();
            m_hasCustom = !m_customPixmap.isNull();
            return m_hasCustom;
        }
    }
    m_customPixmap.load(path);
    m_hasCustom = !m_customPixmap.isNull();
    return m_hasCustom;
}

void CatWindow::showCat(const QString& mediaPath, bool playSound, const QString& label) {
    m_mediaPath = mediaPath.trimmed();
    m_label = label.trimmed();
    m_sound = playSound;
    loadCustomMedia(m_mediaPath);

    QScreen* screen = QApplication::screenAt(QCursor::pos());
    if (!screen) screen = QApplication::primaryScreen();
    if (!screen) return;

    setGeometry(screen->geometry());
    m_doneButton->hide();
    m_snoozeButton->hide();
    layoutButtons();

    // pick a different cat each time
    if (!m_photos.isEmpty()) {
        int next = QRandomGenerator::global()->bounded(int(m_photos.size()));
        if (next == m_photoIndex) next = (next + 1) % m_photos.size();
        m_photoIndex = next;
    }

    m_lastMeowAt = -10.0;
    m_nextMeowAt = kFirstMeowAt;
    m_clock.restart();
    showFullScreen();
    raise();
    activateWindow();
    setFocus();
    m_frameTimer->start();
    m_autoHideTimer->start(kAutoHideMs);
}

void CatWindow::dismiss() {
    m_frameTimer->stop();
    m_autoHideTimer->stop();
    m_movie->stop();
    hide();
}

void CatWindow::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape || event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        dismiss();
        return;
    }
    QWidget::keyPressEvent(event);
}

void CatWindow::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    layoutButtons();
}

void CatWindow::layoutButtons() {
    m_doneButton->adjustSize();
    m_snoozeButton->adjustSize();
    // Bottom corners, so the buttons never cover the sign the cat is holding.
    const int margin = std::max(24, height() / 30);
    m_doneButton->move(margin, height() - m_doneButton->height() - margin);
    m_snoozeButton->move(width() - m_snoozeButton->width() - margin,
                         height() - m_snoozeButton->height() - margin);
}

void CatWindow::tick() {
    const double t = m_clock.elapsed() / 1000.0;
    if (t >= m_nextMeowAt) {
        if (m_sound) m_meow->play();
        m_lastMeowAt = t;
        m_nextMeowAt = t + kMeowEvery;
    }
    if (t > kButtonsAt && !m_doneButton->isVisible()) {
        m_doneButton->show();
        m_snoozeButton->show();
        m_doneButton->raise();
        m_snoozeButton->raise();
    }
    update();
}

void CatWindow::drawBackdrop(QPainter& p, double t) {
    // Only visible behind custom GIFs/images: a cool aqua wash.
    const double a = std::clamp(t / 0.8, 0.0, 1.0);
    QLinearGradient g(0, 0, width(), height());
    g.setColorAt(0, QColor(143, 216, 255, int(235 * a)));
    g.setColorAt(1, QColor(201, 182, 255, int(235 * a)));
    p.fillRect(rect(), g);
}

void CatWindow::drawBubbles(QPainter& p, double t, double alpha) {
    for (int i = 0; i < 16; ++i) {
        const double seed = i * 12.9898;
        const double fx = std::abs(std::fmod(std::sin(seed) * 43758.5453, 1.0));
        const double speed = 0.05 + 0.07 * std::abs(std::fmod(std::sin(seed * 2) * 9301.0, 1.0));
        const double radius = height() * (0.012 + 0.03 * std::abs(std::fmod(std::sin(seed * 3) * 777.0, 1.0)));
        const double x = fx * width() + std::sin(t * 1.3 + i) * radius;
        const double y = height() * (1.1 - std::fmod(t * speed + fx, 1.2));
        p.setPen(QPen(QColor(255, 255, 255, int(150 * alpha)), 2));
        p.setBrush(QColor(143, 216, 255, int(60 * alpha)));
        p.drawEllipse(QPointF(x, y), radius, radius);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, int(170 * alpha)));
        p.drawEllipse(QPointF(x - radius * 0.35, y - radius * 0.35), radius * 0.22, radius * 0.22);
    }
}

void CatWindow::drawCustomCat(QPainter& p, const QRectF& area) {
    if (m_customPixmap.isNull()) return;
    const QSizeF s = QSizeF(m_customPixmap.size()).scaled(area.size(), Qt::KeepAspectRatio);
    const QRectF r(area.center().x() - s.width() / 2, area.center().y() - s.height() / 2, s.width(), s.height());
    p.drawPixmap(r, m_customPixmap, QRectF(m_customPixmap.rect()));
}

void CatWindow::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    p.fillRect(rect(), Qt::transparent);
    p.setCompositionMode(QPainter::CompositionMode_SourceOver);

    const double t = m_clock.elapsed() / 1000.0;
    const double W = width(), H = height();
    const double intro = easeOutCubic(t / kIntroSeconds);
    const double meowAge = t - m_lastMeowAt;
    const double meowPulse = (meowAge >= 0 && meowAge < kMeowLength)
        ? std::sin(M_PI * std::min(1.0, meowAge / 0.5)) * std::exp(-meowAge * 2.0) : 0.0;

    const QString title = QString::fromUtf8("NGHỈ 5 PHÚT NÀO!");
    const QString subtitle = m_label.isEmpty()
        ? QString::fromUtf8("Uống một ngụm nước nhé!") : m_label;

    const bool usePhoto = !m_hasCustom && m_photoIndex >= 0 && m_photoIndex < m_photos.size();
    if (usePhoto) {
        // Real cat photo, "cover" fitted so the cat floods the whole screen.
        const QPixmap& photo = m_photos[m_photoIndex];
        const double zoom = (1.35 - 0.30 * intro) + 0.015 * t + 0.03 * meowPulse;
        const double scale = std::max(W / photo.width(), H / photo.height()) * zoom;
        const double w = photo.width() * scale, h = photo.height() * scale;
        p.setOpacity(intro);
        p.drawPixmap(QRectF((W - w) / 2, (H - h) * 0.45, w, h), photo, QRectF(photo.rect()));
        p.setOpacity(1.0);

        // darken the bottom so the sign and buttons stay readable
        QLinearGradient shade(0, H * 0.45, 0, H);
        shade.setColorAt(0, QColor(0, 20, 40, 0));
        shade.setColorAt(1, QColor(0, 20, 40, int(190 * intro)));
        p.fillRect(rect(), shade);
    } else {
        drawBackdrop(p, t);
        if (m_hasCustom) {
            const double s = 0.7 + 0.3 * easeOutBack(t / kIntroSeconds);
            drawCustomCat(p, QRectF(W * 0.1, H * 0.04 + 6 * std::sin(t * 3.0), W * 0.8, H * 0.66 * s));
        }
    }
    drawBubbles(p, t, intro);

    // sign slides up from the bottom
    const double raise = easeOutBack((t - kSignAt) / 0.8);
    const double boardW = std::min(W * 0.72, H * 1.45);
    const double boardH = std::min(H * 0.22, boardW * 0.24);
    const double rest = H - boardH - std::max(24.0, H / 30.0) - H * 0.09;
    const double y = rest + (1.0 - std::clamp(raise, 0.0, 1.2)) * (boardH + H * 0.2);
    if (t > kSignAt) {
        p.save();
        const QRectF board(W / 2 - boardW / 2, y, boardW, boardH);
        p.translate(board.center());
        p.rotate(1.2 * std::sin(t * 2.2));
        p.translate(-board.center());
        CatArt::drawSign(p, board, title, subtitle);
        p.restore();
    }

    // "MEO!" pops up around each meow
    if (meowAge >= 0 && meowAge < kMeowLength) {
        const double a = std::clamp(1.0 - meowAge / kMeowLength, 0.0, 1.0);
        const double pop = easeOutBack(meowAge / 0.25);
        const bool left = int(m_lastMeowAt * 10) % 2 == 0;
        const QPointF c(left ? W * 0.17 : W * 0.83, H * 0.2);
        QFont f = p.font();
        f.setBold(true);
        f.setPixelSize(std::max(1, int(H * 0.13 * pop)));
        p.setFont(f);
        const QRectF r(c.x() - W * 0.18, c.y() - H * 0.1, W * 0.36, H * 0.2);
        p.save();
        p.translate(c);
        p.rotate(left ? -8 : 8);
        p.translate(-c);
        p.setPen(QColor(20, 121, 201, int(255 * a)));
        p.drawText(r.translated(4, 4), Qt::AlignCenter, QStringLiteral("MEO!"));
        p.setPen(QColor(255, 255, 255, int(255 * a)));
        p.drawText(r, Qt::AlignCenter, QStringLiteral("MEO!"));
        p.restore();
    }
}
