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
#include <QScreen>
#include <algorithm>
#include <cmath>

namespace {
constexpr double kWalkSeconds = 3.8;     // cat crosses the screen
constexpr double kPopSeconds = 0.8;      // front cat pops up
constexpr double kMeowEvery = 2.2;
constexpr double kMeowLength = 0.9;
constexpr int kAutoHideMs = 5 * 60 * 1000;
constexpr int kSnoozeMinutes = 5;

double easeOutCubic(double x) { x = std::clamp(x, 0.0, 1.0); return 1 - std::pow(1 - x, 3); }
double easeOutBack(double x) {
    x = std::clamp(x, 0.0, 1.0);
    const double c1 = 1.70158, c3 = c1 + 1;
    return 1 + c3 * std::pow(x - 1, 3) + c1 * std::pow(x - 1, 2);
}

const char* kButtonStyle =
    "QPushButton { border:none; border-radius:22px; padding:14px 30px; font-size:20px; font-weight:700; }""QPushButton#done { background:#FF5C9D; color:white; }""QPushButton#done:hover { background:#E8438A; }""QPushButton#snooze { background:rgba(255,255,255,235); color:#C2417A; }""QPushButton#snooze:hover { background:white; }";
}  // namespace

CatWindow::CatWindow(QWidget* parent)
    : QWidget(parent, Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setFocusPolicy(Qt::StrongFocus);

    m_meow = new MeowPlayer(this);

    m_movie = new QMovie(this);
    m_movie->setCacheMode(QMovie::CacheAll);
    connect(m_movie, &QMovie::frameChanged, this, [this]() { m_customPixmap = m_movie->currentPixmap(); });

    m_doneButton = new QPushButton(QString::fromUtf8("✓  Mình dừng việc rồi!"), this);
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
    m_frameTimer->setInterval(16);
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

    m_lastMeowAt = -10.0;
    m_nextMeowAt = 0.2;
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
    if (m_sound && t >= m_nextMeowAt) {
        // the first meow comes with the walk, the next ones follow the cat's arrival
        m_meow->play();
        m_lastMeowAt = t;
        m_nextMeowAt = (t < kWalkSeconds) ? kWalkSeconds : t + kMeowEvery;
    } else if (!m_sound && t >= m_nextMeowAt) {
        m_lastMeowAt = t;  // still animate the mouth
        m_nextMeowAt = (t < kWalkSeconds) ? kWalkSeconds : t + kMeowEvery;
    }
    if (t > kWalkSeconds + kPopSeconds + 0.6 && !m_doneButton->isVisible()) {
        m_doneButton->show();
        m_snoozeButton->show();
        m_doneButton->raise();
        m_snoozeButton->raise();
    }
    update();
}

void CatWindow::drawBackdrop(QPainter& p, double t) {
    const double a = std::clamp(t / 1.0, 0.0, 1.0);
    QLinearGradient g(0, 0, width(), height());
    g.setColorAt(0, QColor(255, 196, 222, int(235 * a)));
    g.setColorAt(1, QColor(214, 196, 255, int(235 * a)));
    p.fillRect(rect(), g);

    // floating hearts
    p.setPen(Qt::NoPen);
    for (int i = 0; i < 14; ++i) {
        const double seed = i * 12.9898;
        const double fx = std::fmod(std::sin(seed) * 43758.5453, 1.0);
        const double x = std::abs(fx) * width();
        const double speed = 0.04 + 0.05 * std::abs(std::fmod(std::sin(seed * 2) * 9301.0, 1.0));
        const double y = height() * (1.1 - std::fmod(t * speed + std::abs(fx), 1.2));
        const double s = height() * (0.025 + 0.03 * std::abs(std::fmod(std::sin(seed * 3) * 777.0, 1.0)));
        p.setBrush(QColor(255, 255, 255, int(120 * a)));
        QPainterPath heart;
        heart.moveTo(x, y + s * 0.3);
        heart.cubicTo(x - s, y - s * 0.6, x - s * 0.2, y - s * 1.1, x, y - s * 0.35);
        heart.cubicTo(x + s * 0.2, y - s * 1.1, x + s, y - s * 0.6, x, y + s * 0.3);
        p.drawPath(heart);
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
    drawBackdrop(p, t);

    const QString title = QString::fromUtf8("DỪNG VIỆC ĐI!");
    const QString subtitle = m_label.isEmpty() ? QString::fromUtf8("Đến giờ nghỉ ngơi rồi, meo meo~") : m_label;

    const double meowAge = t - m_lastMeowAt;
    const double mouth = (meowAge >= 0 && meowAge < kMeowLength)
        ? std::sin(M_PI * meowAge / kMeowLength) * (0.65 + 0.35 * std::sin(meowAge * 22)) : 0.0;

    if (t < kWalkSeconds) {
        // Phase 1: the giant cat crawls across the whole screen.
        const double progress = t / kWalkSeconds;
        const double w = std::min(W * 1.0, H * 1.65);
        const double h = w * 0.6;
        const double x = -w + (W + w) * progress;
        const double y = H - h * 1.02;
        if (m_hasCustom) {
            drawCustomCat(p, QRectF(x, H * 0.12 + 10 * std::sin(t * 9), w, H * 0.8));
        } else {
            CatArt::drawWalkingCat(p, QRectF(x, y, w, h), t * 11.0);
        }
    } else {
        // Phase 2: front-facing cat pops up and holds the sign.
        const double u = (t - kWalkSeconds) / kPopSeconds;
        const double scale = 0.15 + 0.85 * easeOutBack(u);
        const double raise = easeOutCubic((t - kWalkSeconds - kPopSeconds * 0.6) / 0.7);
        const double swing = 2.2 * std::sin(t * 2.4) * raise;
        const double bob = 6 * std::sin(t * 3.0);

        if (m_hasCustom) {
            const double ah = H * 0.62 * scale;
            drawCustomCat(p, QRectF(W * 0.1, H * 0.04 + bob, W * 0.8, ah));
            const QRectF board(W * 0.2, H * (0.70 + (1 - raise) * 0.4), W * 0.6, H * 0.2);
            p.save();
            p.translate(board.center());
            p.rotate(swing);
            p.translate(-board.center());
            CatArt::drawSign(p, board, title, subtitle);
            p.restore();
        } else {
            const double side = H * 1.1 * scale;
            const QRectF cat(W / 2 - side / 2, H - side * 0.95 + bob, side, side);
            CatArt::FrontPose pose;
            pose.mouthOpen = mouth;
            const double phaseT = std::fmod(t, 3.2);
            pose.blink = phaseT > 3.0;
            pose.signRaise = raise;
            pose.swing = swing;
            pose.title = title;
            pose.subtitle = subtitle;
            CatArt::drawFrontCat(p, cat, pose);
        }

        // "MEO!" bubbles around each meow
        if (meowAge >= 0 && meowAge < 1.1) {
            const double a = std::clamp(1.0 - meowAge / 1.1, 0.0, 1.0);
            const double pop = easeOutBack(meowAge / 0.25);
            const int meowIndex = int(m_lastMeowAt * 10) % 2;
            const QPointF c(meowIndex ? W * 0.84 : W * 0.16, H * 0.22);
            QFont f = p.font();
            f.setBold(true);
            f.setPixelSize(std::max(1, int(H * 0.13 * pop)));
            p.setFont(f);
            p.setPen(QColor(255, 255, 255, int(255 * a)));
            const QRectF r(c.x() - W * 0.18, c.y() - H * 0.1, W * 0.36, H * 0.2);
            p.save();
            p.translate(c);
            p.rotate(meowIndex ? 8 : -8);
            p.translate(-c);
            p.setPen(QColor(214, 51, 108, int(255 * a)));
            p.drawText(r.translated(4, 4), Qt::AlignCenter, QStringLiteral("MEO!"));
            p.setPen(QColor(255, 255, 255, int(255 * a)));
            p.drawText(r, Qt::AlignCenter, QStringLiteral("MEO!"));
            p.restore();
        }
    }
}
