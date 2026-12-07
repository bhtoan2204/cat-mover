#include "cat_window.h"
#include "cuda_processor.h"
#include "meow_player.h"
#include <QApplication>
#include <QCursor>
#include <QFileInfo>
#include <QImageReader>
#include <QMouseEvent>
#include <QScreen>
#include <QVBoxLayout>
#include <algorithm>

namespace {
constexpr int kDisplayDurationMs = 10000;
constexpr int kMoveIntervalMs = 16;
constexpr int kMeowIntervalMs = 2500;
constexpr int kScreenMargin = 24;
constexpr int kMaximumWidth = 560;
constexpr int kMaximumHeight = 260;

QString defaultMediaPath() {
    return QStringLiteral(":/cat.gif");
}
}

CatWindow::CatWindow(QWidget* parent)
    : QWidget(parent,
              Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool)
    , m_useCuda(CudaProcessor::isAvailable())
{
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_label = new QLabel(this);
    m_label->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_label);

    m_movie = new QMovie(this);
    m_movie->setCacheMode(QMovie::CacheNone);
    connect(m_movie, &QMovie::error, this, [this]() { useFallback(); });
    connect(m_movie, &QMovie::frameChanged, this, &CatWindow::onFrameChanged);
    loadMedia(QString());

    m_autoHideTimer = new QTimer(this);
    m_autoHideTimer->setSingleShot(true);
    connect(m_autoHideTimer, &QTimer::timeout, this, &CatWindow::stopAndHide);

    m_meow = new MeowPlayer(this);
    m_meowTimer = new QTimer(this);
    connect(m_meowTimer, &QTimer::timeout, m_meow, &MeowPlayer::play);

    m_moveTimer = new QTimer(this);
    m_moveTimer->setTimerType(Qt::PreciseTimer);
    m_moveTimer->setInterval(kMoveIntervalMs);
    connect(m_moveTimer, &QTimer::timeout, this, &CatWindow::updatePosition);
}

void CatWindow::showCat(const QString& mediaPath, bool playSound) {
    loadMedia(mediaPath);

    QScreen* screen = QApplication::screenAt(QCursor::pos());
    if (!screen) screen = QApplication::primaryScreen();
    if (!screen) return;

    const QRect available = screen->availableGeometry();
    const QSize maximumSize(
        std::max(1, std::min(kMaximumWidth, available.width() * 2 / 5)),
        std::max(1, std::min(kMaximumHeight, available.height() / 3)));
    QSize targetSize = m_sourceSize.scaled(maximumSize, Qt::KeepAspectRatio);
    if (targetSize.isEmpty()) targetSize = QSize(400, 183).scaled(maximumSize, Qt::KeepAspectRatio);

    m_autoHideTimer->stop();
    m_moveTimer->stop();
    if (m_movieValid) {
        m_movie->stop();
        m_movie->setScaledSize(targetSize);
    }

    m_label->setFixedSize(targetSize);
    setFixedSize(targetSize);
    if (m_staticImageValid) {
        m_label->setPixmap(m_staticPixmap.scaled(
            targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

    const int y = available.y() + available.height() - height() - kScreenMargin;
    m_startPosition = QPoint(
        available.x() + available.width() - width() - kScreenMargin, y);
    m_endPosition = QPoint(available.x() + kScreenMargin, y);
    if (m_endPosition.x() > m_startPosition.x()) m_endPosition.setX(m_startPosition.x());

    move(m_startPosition);
    show();
    raise();

    if (m_movieValid) {
        m_movie->start();
    }

    m_moveClock.restart();
    m_moveTimer->start();
    m_autoHideTimer->start(kDisplayDurationMs);

    m_meowTimer->stop();
    if (playSound) {
        m_meow->play();
        m_meowTimer->start(kMeowIntervalMs);
    }
}

void CatWindow::onFrameChanged(int frameNumber) {
    if (!m_movieValid || !m_useCuda) return;
    QImage processed = CudaProcessor::processFrame(m_movie->currentImage(), frameNumber);
    if (!processed.isNull()) m_label->setPixmap(QPixmap::fromImage(processed));
}

void CatWindow::updatePosition() {
    if (!m_moveClock.isValid()) return;

    const qreal progress = std::clamp(
        static_cast<qreal>(m_moveClock.elapsed()) / kDisplayDurationMs,
        0.0,
        1.0);
    const int x = m_startPosition.x()
        + static_cast<int>((m_endPosition.x() - m_startPosition.x()) * progress);
    move(x, m_startPosition.y());
}

void CatWindow::stopAndHide() {
    m_autoHideTimer->stop();
    m_meowTimer->stop();
    m_moveTimer->stop();
    if (m_movieValid) m_movie->stop();
    hide();
}

bool CatWindow::loadMedia(const QString& mediaPath) {
    const QString nextMediaPath = mediaPath.trimmed().isEmpty()
        ? defaultMediaPath()
        : mediaPath.trimmed();
    if (nextMediaPath == m_mediaPath && (m_movieValid || m_staticImageValid)) return true;

    m_mediaPath = nextMediaPath;
    m_movie->stop();
    m_movieValid = false;
    m_staticImageValid = false;
    m_staticPixmap = QPixmap();
    m_label->setMovie(nullptr);
    m_label->clear();
    m_label->setStyleSheet(QString());

    const bool isResource = m_mediaPath.startsWith(QStringLiteral(":/"));
    if (!isResource && !QFileInfo::exists(m_mediaPath)) {
        useFallback();
        return false;
    }

    QImageReader reader(m_mediaPath);
    m_sourceSize = reader.size();

    if (reader.supportsAnimation() || m_mediaPath.endsWith(QStringLiteral(".gif"), Qt::CaseInsensitive)) {
        m_movie->setFileName(m_mediaPath);
        m_movie->setCacheMode(QMovie::CacheNone);
        m_movieValid = m_movie->isValid();
        if (m_movieValid) {
            if (!m_useCuda) m_label->setMovie(m_movie);
            if (m_sourceSize.isEmpty()) m_sourceSize = QSize(400, 183);
            return true;
        }
    }

    m_staticPixmap.load(m_mediaPath);
    m_staticImageValid = !m_staticPixmap.isNull();
    if (m_staticImageValid) {
        m_sourceSize = m_staticPixmap.size();
        return true;
    }

    useFallback();
    return false;
}

void CatWindow::useFallback() {
    m_movieValid = false;
    m_staticImageValid = false;
    m_staticPixmap = QPixmap();
    m_sourceSize = QSize(160, 160);
    m_movie->stop();
    m_label->setMovie(nullptr);
    m_label->clear();
    m_label->setText(QString::fromUtf8("🐱"));
    m_label->setStyleSheet("QLabel { font-size: 96px; }");
}

void CatWindow::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        stopAndHide();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}
