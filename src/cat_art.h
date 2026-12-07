#pragma once
#include <QPainter>
#include <QPixmap>
#include <QRectF>
#include <QString>

namespace CatArt {

// Sign board with a water-drop badge, title and subtitle.
void drawSign(QPainter& p, const QRectF& board, const QString& title, const QString& subtitle);

// App icon: a real cat photo (bundled, CC0) cropped to a rounded square.
QPixmap icon(int size);

}  // namespace CatArt
