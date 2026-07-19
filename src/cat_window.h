#pragma once
#include <QWidget>
#include <QElapsedTimer>
#include <QLabel>
#include <QMovie>
#include <QPoint>
#include <QSize>
#include <QTimer>

class CatWindow : public QWidget {
    Q_OBJECT
public:
    explicit CatWindow(QWidget* parent = nullptr);
    void showCat();

protected:
    void mousePressEvent(QMouseEvent* event) override;

private slots:
    void onFrameChanged(int frameNumber);
    void updatePosition();

private:
    void stopAndHide();
    void useFallback();

    QLabel* m_label          = nullptr;
    QMovie* m_movie          = nullptr;
    QTimer* m_autoHideTimer  = nullptr;
    QTimer* m_moveTimer      = nullptr;
    QElapsedTimer m_moveClock;
    QSize   m_sourceSize;
    QPoint  m_startPosition;
    QPoint  m_endPosition;
    bool    m_useCuda        = false;
    bool    m_movieValid     = false;
};
