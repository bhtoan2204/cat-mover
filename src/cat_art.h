#pragma once
#include <QPainter>
#include <QPixmap>
#include <QRectF>
#include <QString>

// Resolution-independent vector cat drawings (no external art needed).
namespace CatArt {

struct FrontPose {
    double mouthOpen = 0.0;   // 0 closed .. 1 wide open
    bool   blink     = false;
    bool   showSign  = true;
    double signRaise = 1.0;   // 0 hidden below .. 1 fully raised
    double swing     = 0.0;   // sign rotation in degrees
    QString title;
    QString subtitle;
};

// Side view of a cat walking; target aspect ratio is 5:3. phase in radians.
void drawWalkingCat(QPainter& p, const QRectF& target, double phase);

// Front view of a cat face + body (square target), optionally holding a sign.
void drawFrontCat(QPainter& p, const QRectF& target, const FrontPose& pose);

// Stand-alone sign board (used with custom GIFs).
void drawSign(QPainter& p, const QRectF& board, const QString& title, const QString& subtitle);

QPixmap icon(int size);

}  // namespace CatArt
