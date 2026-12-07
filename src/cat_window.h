#pragma once
#include <QWidget>
#include <QElapsedTimer>
#include <QLabel>
#include <QMovie>
#include <QPoint>
#include <QPixmap>
#include <QSize>
#include <QString>
#include <QTimer>

class MeowPlayer;

class CatWindow : public QWidget {
    Q_OBJECT
public:
    explicit CatWindow(QWidget* parent = nullptr);
    void showCat(const QString& mediaPath = QString(), bool playSound = true);

protected:
    void mousePressEvent(QMouseEvent* event) override;

private slots:
    void onFrameChanged(int frameNumber);
    void updatePosition();

private:
    bool loadMedia(const QString& mediaPath);
    void stopAndHide();
    void useFallback();

    QLabel* m_label          = nullptr;
    QMovie* m_movie          = nullptr;
    QTimer* m_autoHideTimer  = nullptr;
    QTimer* m_moveTimer      = nullptr;
    QTimer* m_meowTimer      = nullptr;
    MeowPlayer* m_meow       = nullptr;
    QElapsedTimer m_moveClock;
    QSize   m_sourceSize;
    QPoint  m_startPosition;
    QPoint  m_endPosition;
    QString m_mediaPath;
    QPixmap m_staticPixmap;
    bool    m_useCuda        = false;
    bool    m_movieValid     = false;
    bool    m_staticImageValid = false;
};
