#pragma once
#include <QElapsedTimer>
#include <QMovie>
#include <QPixmap>
#include <QString>
#include <QTimer>
#include <QWidget>

#include "app_settings.h"

class MeowPlayer;
class QPushButton;

// Full-screen overlay: a real cat GIF plays over a blurred copy of itself, meows, and a
// "take a 5 minute break, drink some water" sign slides up until dismissed.
class CatWindow : public QWidget {
    Q_OBJECT
public:
    explicit CatWindow(QWidget* parent = nullptr);
    void showCat(const QString& mediaPath = QString(), bool playSound = true,
                 const QString& label = QString());

signals:
    // User asked to be reminded again; carries the original alarm settings.
    void snoozeRequested(const QString& mediaPath, bool playSound, const QString& label, int minutes);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void tick();
    void dismiss();
    void layoutButtons();
    bool loadCustomMedia(const QString& mediaPath);
    void drawCustomCat(QPainter& p, const QRectF& area);
    void drawBackdrop(QPainter& p, double t);
    void drawBubbles(QPainter& p, double t, double alpha);

    QTimer* m_frameTimer = nullptr;
    QTimer* m_autoHideTimer = nullptr;
    MeowPlayer* m_meow = nullptr;
    QPushButton* m_doneButton = nullptr;
    QPushButton* m_snoozeButton = nullptr;
    QElapsedTimer m_clock;

    QMovie* m_movie = nullptr;
    QPixmap m_customPixmap;
    bool m_hasCustom = false;
    int m_bundledIndex = -1;

    AppSettings m_cfg = AppSettings::defaults();
    QString m_mediaPath;
    QString m_label;
    bool m_sound = true;
    double m_lastMeowAt = -10.0;
    double m_nextMeowAt = 0.0;
};
