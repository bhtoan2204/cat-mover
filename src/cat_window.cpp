#include "cat_window.h"
#include "cuda_processor.h"
#include <QApplication>
#include <QScreen>
#include <QMouseEvent>
#include <QVBoxLayout>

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

    m_movie = new QMovie(":/nyan-cat.gif", {}, this);

    if (m_useCuda) {
        connect(m_movie, &QMovie::frameChanged, this, &CatWindow::onFrameChanged);
    } else {
        m_label->setMovie(m_movie);
    }

    m_autoHideTimer = new QTimer(this);
    m_autoHideTimer->setSingleShot(true);
    connect(m_autoHideTimer, &QTimer::timeout, this, [this]() {
        m_movie->stop();
        hide();
    });
}

void CatWindow::showCat() {
    m_movie->start();

    QScreen* screen = QApplication::primaryScreen();
    QRect sg = screen->availableGeometry();

    // Try to get actual movie size; fall back to a safe default
    QSize sz = m_movie->currentPixmap().size();
    if (sz.isEmpty()) sz = QSize(400, 200);
    resize(sz);

    move(sg.right() - sz.width() - 24, sg.bottom() - sz.height() - 24);
    show();
    raise();

    m_autoHideTimer->start(10000);
}

void CatWindow::onFrameChanged(int frameNumber) {
    QImage processed = CudaProcessor::processFrame(m_movie->currentImage(), frameNumber);
    m_label->setPixmap(QPixmap::fromImage(processed));

    // Auto-fit window to first frame
    if (frameNumber == 0 && !processed.isNull()) {
        resize(processed.size());
        QScreen* screen = QApplication::primaryScreen();
        QRect sg = screen->availableGeometry();
        move(sg.right() - width() - 24, sg.bottom() - height() - 24);
    }
}

void CatWindow::mousePressEvent(QMouseEvent* event) {
    Q_UNUSED(event);
    m_autoHideTimer->stop();
    m_movie->stop();
    hide();
}
