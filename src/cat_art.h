#pragma once
#include <QColor>
#include <QPainter>
#include <QPixmap>
#include <QRectF>
#include <QString>

namespace CatArt {

// How the sign board looks (all user-configurable).
struct SignStyle {
    QString fontFamily;                       // empty = system default
    bool    bold       = true;
    bool    italic     = false;
    QColor  title      = QColor("#1479C9");
    QColor  subtitle   = QColor("#4A6B80");
    QColor  background = QColor("#FFFFFF");
    QColor  accent     = QColor("#35A7E8");   // border + water drop
    double  radius     = 0.22;                // corner radius as a fraction of the board height
};

// Sign board with a water-drop badge, title and subtitle.
void drawSign(QPainter& p, const QRectF& board, const QString& title, const QString& subtitle,
              const SignStyle& style = SignStyle());

// App icon: a real cat photo (bundled, CC0) cropped to a rounded square.
QPixmap icon(int size);

}  // namespace CatArt
