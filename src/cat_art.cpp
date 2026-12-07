#include "cat_art.h"
#include <QFontMetricsF>
#include <QLinearGradient>
#include <QPainterPath>
#include <algorithm>
#include <array>
#include <cmath>

namespace {
const QColor kInk("#5B3A4B");
const QColor kFur("#FFF4E6");
const QColor kFurShade("#F3DFC8");
const QColor kStripe("#F2B880");
const QColor kPink("#FF8FB3");
const QColor kHotPink("#FF6FA5");

void inkPen(QPainter& p, double w) {
    p.setPen(QPen(kInk, w, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
}

void drawBow(QPainter& p, QPointF c, double s) {
    p.save();
    p.translate(c);
    p.scale(s, s);
    inkPen(p, 6);
    p.setBrush(kHotPink);
    QPainterPath l; l.moveTo(0, 0); l.lineTo(-70, -42); l.lineTo(-70, 42); l.closeSubpath();
    QPainterPath r; r.moveTo(0, 0); r.lineTo(70, -42); r.lineTo(70, 42); r.closeSubpath();
    p.drawPath(l);
    p.drawPath(r);
    p.drawEllipse(QPointF(0, 0), 22, 22);
    p.restore();
}

void drawCatEars(QPainter& p, QPointF lA, QPointF lB, QPointF lC,
                 QPointF rA, QPointF rB, QPointF rC) {
    auto tri = [](QPointF a, QPointF b, QPointF c) {
        QPainterPath path; path.moveTo(a); path.lineTo(b); path.lineTo(c); path.closeSubpath();
        return path;
    };
    inkPen(p, 8);
    p.setBrush(kFur);
    p.drawPath(tri(lA, lB, lC));
    p.drawPath(tri(rA, rB, rC));
    p.setPen(Qt::NoPen);
    p.setBrush(kPink);
    auto shrink = [](QPointF a, QPointF b, QPointF c) {
        const QPointF m = (a + b + c) / 3.0;
        return std::array<QPointF, 3>{m + (a - m) * 0.55, m + (b - m) * 0.55, m + (c - m) * 0.55};
    };
    for (auto t : {shrink(lA, lB, lC), shrink(rA, rB, rC)})
        p.drawPath(tri(t[0], t[1], t[2]));
}

void fitText(QPainter& p, const QRectF& rect, const QString& text, int maxPx, bool bold) {
    QFont f = p.font();
    f.setBold(bold);
    int px = maxPx;
    for (; px > 10; px -= 4) {
        f.setPixelSize(px);
        if (QFontMetricsF(f).horizontalAdvance(text) <= rect.width()) break;
    }
    f.setPixelSize(px);
    p.setFont(f);
    p.drawText(rect, Qt::AlignCenter, text);
}
}  // namespace

namespace CatArt {

void drawSign(QPainter& p, const QRectF& board, const QString& title, const QString& subtitle) {
    p.save();
    const double r = board.height() * 0.14;
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 40));
    p.drawRoundedRect(board.translated(0, board.height() * 0.04), r, r);
    p.setPen(QPen(kHotPink, std::max(4.0, board.height() * 0.035)));
    QLinearGradient g(board.topLeft(), board.bottomLeft());
    g.setColorAt(0, QColor("#FFFFFF"));
    g.setColorAt(1, QColor("#FFF0F6"));
    p.setBrush(g);
    p.drawRoundedRect(board, r, r);

    const double pad = board.width() * 0.06;
    const double titlePad = board.width() * 0.14;  // keep clear of the cat's paws
    const QRectF titleRect(board.left() + titlePad, board.top() + board.height() * 0.10,
                           board.width() - 2 * titlePad, board.height() * 0.45);
    const QRectF subRect(board.left() + pad, board.top() + board.height() * 0.58,
                         board.width() - 2 * pad, board.height() * 0.30);
    p.setPen(QColor("#D6336C"));
    fitText(p, titleRect, title, int(board.height() * 0.42), true);
    p.setPen(QColor("#8A5A70"));
    fitText(p, subRect, subtitle, int(board.height() * 0.18), false);
    p.restore();
}

void drawFrontCat(QPainter& p, const QRectF& target, const FrontPose& pose) {
    p.save();
    p.translate(target.topLeft());
    p.scale(target.width() / 1000.0, target.height() / 1000.0);
    p.setRenderHint(QPainter::Antialiasing);

    // body
    inkPen(p, 8);
    p.setBrush(kFur);
    p.drawEllipse(QPointF(500, 900), 400, 330);
    p.setPen(Qt::NoPen);
    p.setBrush(kFurShade);
    p.drawEllipse(QPointF(500, 1010), 150, 90);

    drawCatEars(p, {185, 340}, {200, 55}, {440, 165}, {815, 340}, {800, 55}, {560, 165});

    // head
    inkPen(p, 8);
    p.setBrush(kFur);
    p.drawEllipse(QPointF(500, 430), 365, 300);

    // forehead stripes
    p.setPen(QPen(kStripe, 18, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(500, 150), QPointF(500, 225));
    p.drawLine(QPointF(430, 162), QPointF(445, 220));
    p.drawLine(QPointF(570, 162), QPointF(555, 220));

    drawBow(p, {265, 205}, 1.0);

    // cheeks
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 143, 179, 130));
    p.drawEllipse(QPointF(235, 520), 75, 42);
    p.drawEllipse(QPointF(765, 520), 75, 42);

    // eyes
    for (double cx : {345.0, 655.0}) {
        if (pose.blink) {
            p.setPen(QPen(kInk, 12, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(QRectF(cx - 55, 385, 110, 60), 200 * 16, 140 * 16);
        } else {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#3B2A33"));
            p.drawEllipse(QPointF(cx, 410), 58, 80);
            p.setBrush(Qt::white);
            p.drawEllipse(QPointF(cx - 17, 378), 22, 22);
            p.drawEllipse(QPointF(cx + 18, 440), 10, 10);
        }
    }

    // nose + mouth
    p.setPen(QPen(kInk, 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(kPink);
    QPainterPath nose; nose.moveTo(463, 478); nose.lineTo(537, 478); nose.lineTo(500, 520); nose.closeSubpath();
    p.drawPath(nose);

    if (pose.mouthOpen > 0.05) {
        const double h = 25 + 85 * pose.mouthOpen;
        const QRectF mouth(450, 535, 100, h);
        p.setPen(QPen(kInk, 7));
        p.setBrush(QColor("#8B2E4F"));
        p.drawEllipse(mouth);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#FF8FA8"));
        p.drawEllipse(QRectF(468, 535 + h * 0.55, 64, h * 0.45));
    } else {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(kInk, 7, Qt::SolidLine, Qt::RoundCap));
        QPainterPath m;
        m.moveTo(500, 520); m.lineTo(500, 548);
        m.moveTo(500, 548); m.quadTo(470, 585, 432, 548);
        m.moveTo(500, 548); m.quadTo(530, 585, 568, 548);
        p.drawPath(m);
    }

    // whiskers
    p.setPen(QPen(QColor(91, 58, 75, 170), 6, Qt::SolidLine, Qt::RoundCap));
    for (int side : {-1, 1}) {
        const double x0 = 500 + side * 275, x1 = 500 + side * 450;
        p.drawLine(QPointF(x0, 520), QPointF(x1, 480));
        p.drawLine(QPointF(x0, 548), QPointF(x1 + side * 10, 548));
        p.drawLine(QPointF(x0, 576), QPointF(x1, 616));
    }

    if (pose.showSign) {
        const double raise = std::clamp(pose.signRaise, 0.0, 1.0);
        const double off = (1.0 - raise) * 600.0;
        p.save();
        p.translate(500, 1000);
        p.rotate(pose.swing);
        p.translate(-500, -1000);
        const QRectF board(80, 640 + off, 840, 300);
        drawSign(p, board, pose.title, pose.subtitle);
        // paws gripping the board
        for (double cx : {board.left() + 20, board.right() - 20}) {
            inkPen(p, 8);
            p.setBrush(kFur);
            p.drawEllipse(QPointF(cx, board.top() + 40), 85, 72);
            p.setPen(QPen(kInk, 5, Qt::SolidLine, Qt::RoundCap));
            for (double dx : {-28.0, 0.0, 28.0})
                p.drawLine(QPointF(cx + dx, board.top() + 40), QPointF(cx + dx, board.top() + 75));
        }
        p.restore();
    }
    p.restore();
}

void drawWalkingCat(QPainter& p, const QRectF& target, double phase) {
    p.save();
    p.translate(target.topLeft());
    p.scale(target.width() / 1000.0, target.height() / 600.0);
    p.setRenderHint(QPainter::Antialiasing);

    const double bob = 8 * std::sin(phase * 2);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 45));
    p.drawEllipse(QPointF(480, 575), 340, 26);
    p.translate(0, bob);

    auto leg = [&](double x, double ph, const QColor& fill) {
        p.save();
        p.translate(x, 390);
        p.rotate(30 * std::sin(phase + ph));
        inkPen(p, 7);
        p.setBrush(fill);
        p.drawRoundedRect(QRectF(-38, 0, 76, 190), 38, 38);
        p.drawEllipse(QPointF(0, 190), 48, 30);
        p.restore();
    };

    // tail
    const double sw = 40 * std::sin(phase * 0.9);
    QPainterPath tail;
    tail.moveTo(200, 320);
    tail.cubicTo(70, 330, 40 + sw, 200, 120 + sw, 70);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(kInk, 62, Qt::SolidLine, Qt::RoundCap));
    p.drawPath(tail);
    p.setPen(QPen(kFur, 46, Qt::SolidLine, Qt::RoundCap));
    p.drawPath(tail);
    p.setPen(QPen(kStripe, 46, Qt::SolidLine, Qt::FlatCap));
    {
        QPainterPath tip; tip.moveTo(75 + sw, 160); tip.lineTo(130 + sw, 70);
        p.setPen(QPen(kStripe, 46, Qt::SolidLine, Qt::RoundCap));
        p.drawPath(tip);
    }

    leg(350, M_PI, kFurShade);
    leg(660, 0.0, kFurShade);

    inkPen(p, 8);
    p.setBrush(kFur);
    p.drawEllipse(QPointF(480, 310), 300, 160);
    p.setPen(QPen(kStripe, 18, Qt::SolidLine, Qt::RoundCap));
    for (double x : {380.0, 470.0, 560.0}) {
        QPainterPath s; s.moveTo(x, 175); s.quadTo(x + 15, 215, x - 5, 250);
        p.drawPath(s);
    }

    leg(310, 0.0, kFur);
    leg(620, M_PI, kFur);

    // head
    p.save();
    p.translate(815, 235);
    p.rotate(4 * std::sin(phase));
    p.translate(-815, -235);
    drawCatEars(p, {700, 150}, {715, 20}, {810, 100}, {930, 150}, {915, 20}, {820, 100});
    inkPen(p, 8);
    p.setBrush(kFur);
    p.drawEllipse(QPointF(815, 235), 140, 125);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 143, 179, 130));
    p.drawEllipse(QPointF(720, 275), 30, 18);
    p.drawEllipse(QPointF(910, 275), 30, 18);
    p.setBrush(QColor("#3B2A33"));
    p.drawEllipse(QPointF(765, 225), 17, 26);
    p.drawEllipse(QPointF(865, 225), 17, 26);
    p.setBrush(Qt::white);
    p.drawEllipse(QPointF(760, 214), 6, 6);
    p.drawEllipse(QPointF(860, 214), 6, 6);
    p.setPen(QPen(kInk, 4));
    p.setBrush(kPink);
    QPainterPath nose; nose.moveTo(802, 258); nose.lineTo(828, 258); nose.lineTo(815, 274); nose.closeSubpath();
    p.drawPath(nose);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(kInk, 5, Qt::SolidLine, Qt::RoundCap));
    QPainterPath m; m.moveTo(815, 274); m.quadTo(802, 298, 785, 276);
    m.moveTo(815, 274); m.quadTo(828, 298, 845, 276);
    p.drawPath(m);
    drawBow(p, {738, 140}, 0.45);
    p.restore();

    p.restore();
}

QPixmap icon(int size) {
    QPixmap px(size, size);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient g(0, 0, size, size);
    g.setColorAt(0, QColor("#FFC1DA"));
    g.setColorAt(1, QColor("#C9B6FF"));
    p.setPen(Qt::NoPen);
    p.setBrush(g);
    p.drawRoundedRect(QRectF(0, 0, size, size), size * 0.22, size * 0.22);
    FrontPose pose;
    pose.showSign = false;
    drawFrontCat(p, QRectF(size * 0.1, size * 0.12, size * 0.8, size * 0.8), pose);
    p.end();
    return px;
}

}  // namespace CatArt
