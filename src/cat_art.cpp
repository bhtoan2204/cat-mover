#include "cat_art.h"
#include <QFontMetricsF>
#include <QLinearGradient>
#include <QPainterPath>
#include <algorithm>

namespace {
void fitText(QPainter& p, const QRectF& rect, const QString& text, int maxPx, bool bold, bool italic) {
    QFont f = p.font();
    f.setBold(bold);
    f.setItalic(italic);
    int px = maxPx;
    for (; px > 10; px -= 2) {
        f.setPixelSize(px);
        if (QFontMetricsF(f).horizontalAdvance(text) <= rect.width()) break;
    }
    f.setPixelSize(px);
    p.setFont(f);
    p.drawText(rect, Qt::AlignCenter, text);
}

void drawDrop(QPainter& p, const QRectF& r, const QColor& accent) {
    QPainterPath drop;
    const double cx = r.center().x();
    drop.moveTo(cx, r.top());
    drop.cubicTo(cx + r.width() * 0.15, r.top() + r.height() * 0.30,
                 r.right(), r.top() + r.height() * 0.50,
                 r.right(), r.top() + r.height() * 0.68);
    drop.cubicTo(r.right(), r.bottom() - r.height() * 0.02,
                 r.left(), r.bottom() - r.height() * 0.02,
                 r.left(), r.top() + r.height() * 0.68);
    drop.cubicTo(r.left(), r.top() + r.height() * 0.50,
                 cx - r.width() * 0.15, r.top() + r.height() * 0.30,
                 cx, r.top());
    QLinearGradient g(r.topLeft(), r.bottomRight());
    g.setColorAt(0, accent.lighter(150));
    g.setColorAt(1, accent.darker(110));
    p.setPen(Qt::NoPen);
    p.setBrush(g);
    p.drawPath(drop);
    p.setBrush(QColor(255, 255, 255, 170));
    p.drawEllipse(QRectF(r.left() + r.width() * 0.22, r.top() + r.height() * 0.52,
                         r.width() * 0.16, r.height() * 0.2));
}
}  // namespace

namespace CatArt {

void drawSign(QPainter& p, const QRectF& board, const QString& title, const QString& subtitle,
              const SignStyle& style) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    const double r = board.height() * std::clamp(style.radius, 0.0, 0.5);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 55));
    p.drawRoundedRect(board.translated(0, board.height() * 0.05), r, r);
    p.setPen(QPen(style.accent, std::max(4.0, board.height() * 0.035)));
    QLinearGradient g(board.topLeft(), board.bottomLeft());
    g.setColorAt(0, style.background);
    g.setColorAt(1, style.background.darker(104));
    p.setBrush(g);
    p.drawRoundedRect(board, r, r);

    QFont base = p.font();
    if (!style.fontFamily.isEmpty()) base.setFamily(style.fontFamily);
    p.setFont(base);

    const double dropSize = board.height() * 0.62;
    drawDrop(p, QRectF(board.left() + board.height() * 0.2, board.center().y() - dropSize / 2,
                       dropSize * 0.72, dropSize), style.accent);

    const double textLeft = board.left() + board.height() * 0.2 + dropSize * 0.72 + board.height() * 0.15;
    const double textWidth = board.right() - board.height() * 0.2 - textLeft;
    const QRectF titleRect(textLeft, board.top() + board.height() * 0.10, textWidth, board.height() * 0.45);
    const QRectF subRect(textLeft, board.top() + board.height() * 0.58, textWidth, board.height() * 0.30);
    p.setPen(style.title);
    fitText(p, titleRect, title, int(board.height() * 0.42), style.bold, style.italic);
    p.setPen(style.subtitle);
    fitText(p, subRect, subtitle, int(board.height() * 0.2), false, style.italic);
    p.restore();
}

QPixmap icon(int size) {
    QPixmap px(size, size);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);

    QPainterPath clip;
    clip.addRoundedRect(QRectF(0, 0, size, size), size * 0.22, size * 0.22);
    p.setClipPath(clip);
    QLinearGradient g(0, 0, size, size);
    g.setColorAt(0, QColor("#8FD8FF"));
    g.setColorAt(1, QColor("#C9B6FF"));
    p.fillRect(QRectF(0, 0, size, size), g);

    static const QPixmap photo(QStringLiteral(":/cats/cat1.jpg"));
    if (!photo.isNull()) {
        // square crop around the cat's face
        const QRectF src(photo.width() * 0.19, photo.height() * 0.03,
                         photo.width() * 0.53, photo.width() * 0.53);
        p.drawPixmap(QRectF(0, 0, size, size), photo, src);
    }
    p.setClipping(false);
    p.setPen(QPen(QColor(255, 255, 255, 200), std::max(1.0, size * 0.025)));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(QRectF(0, 0, size, size).adjusted(size * 0.012, size * 0.012, -size * 0.012, -size * 0.012),
                      size * 0.22, size * 0.22);
    p.end();
    return px;
}

}  // namespace CatArt
