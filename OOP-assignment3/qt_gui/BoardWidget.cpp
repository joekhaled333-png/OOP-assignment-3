#include "BoardWidget.h"

#include <algorithm>
#include <cmath>

#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QVariantAnimation>

#include "Theme.h"

namespace {

QPointF eventPos(QMouseEvent* e) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return e->position();
#else
    return e->localPos();
#endif
}

QColor ownerColor(int owner) {
    if (owner == 1) return theme::player1();
    if (owner == 2) return theme::player2();
    return theme::text();
}

}  // namespace

BoardWidget::BoardWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    anim_ = new QVariantAnimation(this);
    anim_->setStartValue(0.0);
    anim_->setEndValue(1.0);
    connect(anim_, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        animValue_ = v.toDouble();
        update();
    });
    connect(anim_, &QVariantAnimation::finished, this, [this]() {
        animValue_ = 1.0;
        update();
    });
}

void BoardWidget::setSession(gui::GameSession* session) {
    session_ = session;
    cells_.clear();
    resetAnimation();
    update();
}

void BoardWidget::resetAnimation() {
    anim_->stop();
    animValue_ = 1.0;
    animRow_ = animCol_ = -1;
    hoverRow_ = hoverCol_ = -1;
    last_.reset();
}

void BoardWidget::refresh(bool animate) {
    if (!session_) return;
    cells_ = session_->view();
    sub_ = session_->subBoards();
    last_ = session_->lastMove();

    if (animate && last_) {
        animRow_ = last_->first;
        animCol_ = last_->second;
        const bool column = session_->info().input == gui::InputKind::Column;
        anim_->stop();
        anim_->setEasingCurve(column ? QEasingCurve::OutBounce : QEasingCurve::OutBack);
        anim_->setDuration(column ? 520 : 260);
        animValue_ = 0.0;
        anim_->start();
    }
    update();
}

bool BoardWidget::animating() const {
    return anim_->state() == QAbstractAnimation::Running;
}

bool BoardWidget::humanCanClick() const {
    return session_ && session_->outcome() == gui::Outcome::InProgress && session_->currentIsHuman();
}

BoardWidget::Layout BoardWidget::computeLayout() const {
    Layout l;
    l.rows = static_cast<int>(cells_.size());
    l.cols = l.rows ? static_cast<int>(cells_[0].size()) : 0;
    if (!l.rows || !l.cols) return l;

    const bool column = session_ && session_->info().input == gui::InputKind::Column;
    const double margin = 14.0;
    const double rowsEff = l.rows + (column ? 1 : 0);  // one extra row above for the hover disc
    l.cell = std::min({(width() - 2 * margin) / l.cols, (height() - 2 * margin) / rowsEff, 140.0});
    l.cell = std::max(l.cell, 10.0);
    l.x0 = (width() - l.cell * l.cols) / 2.0;
    l.y0 = (height() - l.cell * rowsEff) / 2.0 + (column ? l.cell : 0.0);
    return l;
}

QRectF BoardWidget::cellRect(const Layout& l, int r, int c) const {
    return QRectF(l.x0 + c * l.cell, l.y0 + r * l.cell, l.cell, l.cell);
}

bool BoardWidget::hitTest(const QPointF& pt, int& row, int& col) const {
    const Layout l = computeLayout();
    if (!l.rows) return false;
    col = static_cast<int>(std::floor((pt.x() - l.x0) / l.cell));
    row = static_cast<int>(std::floor((pt.y() - l.y0) / l.cell));
    if (col < 0 || col >= l.cols) return false;

    if (session_ && session_->info().input == gui::InputKind::Column) {
        if (pt.y() < l.y0 - l.cell || pt.y() > l.y0 + l.rows * l.cell) return false;
        row = 0;
        return true;
    }
    if (row < 0 || row >= l.rows) return false;
    return cells_[row][col].playable;
}

void BoardWidget::mouseMoveEvent(QMouseEvent* e) {
    int r = -1, c = -1;
    if (!hitTest(eventPos(e), r, c)) r = c = -1;
    if (r != hoverRow_ || c != hoverCol_) {
        hoverRow_ = r;
        hoverCol_ = c;
        setCursor(r >= 0 && humanCanClick() ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
}

void BoardWidget::leaveEvent(QEvent*) {
    hoverRow_ = hoverCol_ = -1;
    update();
}

void BoardWidget::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton) return;
    int r = -1, c = -1;
    if (hitTest(eventPos(e), r, c)) emit cellClicked(r, c);
}

// ---------------------------------------------------------------------------
// Painting
// ---------------------------------------------------------------------------
void BoardWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);
    p.fillRect(rect(), theme::bg());
    if (!session_ || cells_.empty()) return;

    const Layout l = computeLayout();
    if (session_->info().input == gui::InputKind::Column) paintColumn(p, l);
    else paintGrid(p, l);
}

void BoardWidget::drawMark(QPainter& p, const QRectF& tile, const gui::CellView& cv, double scale,
                           bool vectorMarks, double opacity) {
    const double s = tile.width() * scale;
    const QPointF ctr = tile.center();
    const QRectF box(ctr.x() - s / 2, ctr.y() - s / 2, s, s);
    QColor col = ownerColor(cv.owner);
    col.setAlphaF(opacity);
    const QString t = QString::fromStdString(cv.text);

    p.save();
    if (vectorMarks && t == "X") {
        const double m = s * 0.20;
        p.setPen(QPen(col, s * 0.13, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(box.topLeft() + QPointF(m, m), box.bottomRight() - QPointF(m, m));
        p.drawLine(box.topRight() + QPointF(-m, m), box.bottomLeft() + QPointF(m, -m));
    } else if (vectorMarks && t == "O") {
        const double m = s * 0.18;
        p.setPen(QPen(col, s * 0.13));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(box.adjusted(m, m, -m, -m));
    } else {
        QFont f = font();
        f.setBold(true);
        f.setPixelSize(std::max(8, static_cast<int>(s * (t.size() > 1 ? 0.42 : 0.62))));
        p.setFont(f);
        p.setPen(col);
        p.drawText(box, Qt::AlignCenter, t);
    }
    p.restore();
}

void BoardWidget::paintGrid(QPainter& p, const Layout& l) {
    const auto& info = session_->info();
    const bool ultimate = info.ultimate;
    const bool vectorMarks = info.pick == gui::PickKind::None;
    const QColor accent(QString::fromStdString(info.accent));
    const bool canClick = humanCanClick();
    const double inset = l.cell * (ultimate ? 0.07 : 0.05);
    const double radius = l.cell * (ultimate ? 0.16 : 0.18);

    // Ultimate: one dark panel behind each 3x3 block
    if (ultimate) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#0f1a30"));
        for (int br = 0; br < 3; ++br)
            for (int bc = 0; bc < 3; ++bc) {
                const QRectF block(l.x0 + bc * 3 * l.cell, l.y0 + br * 3 * l.cell, 3 * l.cell, 3 * l.cell);
                p.drawRoundedRect(block.adjusted(2, 2, -2, -2), 14, 14);
            }
    }

    for (int r = 0; r < l.rows; ++r) {
        for (int c = 0; c < l.cols; ++c) {
            const gui::CellView& cv = cells_[r][c];
            if (!cv.playable) continue;
            const QRectF tile = cellRect(l, r, c).adjusted(inset, inset, -inset, -inset);

            const bool empty = cv.text.empty() && !cv.hidden;
            const bool hovered = canClick && r == hoverRow_ && c == hoverCol_ && (empty || cv.target || cv.owner != 0);
            QColor fill = hovered ? theme::tileHover() : theme::tile();
            if (cv.hidden) fill = QColor("#2a2550");

            p.setPen(Qt::NoPen);
            p.setBrush(fill);
            p.drawRoundedRect(tile, radius, radius);

            if (cv.highlight) {
                QColor glow = accent;
                glow.setAlpha(80);
                p.setBrush(glow);
                p.drawRoundedRect(tile, radius, radius);
                p.setBrush(Qt::NoBrush);
                p.setPen(QPen(accent, 2.5));
                p.drawRoundedRect(tile, radius, radius);
            }

            if (last_ && last_->first == r && last_->second == c && !cv.highlight) {
                p.setBrush(Qt::NoBrush);
                p.setPen(QPen(QColor(255, 255, 255, 70), 2));
                p.drawRoundedRect(tile, radius, radius);
            }

            // pop-in animation for the piece that was just played
            double scale = 0.72;
            if (animating() && r == animRow_ && c == animCol_) scale *= std::max(0.1, 0.35 + 0.65 * animValue_);

            if (cv.hidden) {
                QFont f = font();
                f.setBold(true);
                f.setPixelSize(std::max(8, static_cast<int>(tile.width() * 0.45)));
                p.setFont(f);
                p.setPen(theme::muted());
                p.drawText(tile, Qt::AlignCenter, "?");
            } else if (!cv.text.empty()) {
                drawMark(p, tile, cv, scale, vectorMarks);
            }

            if (cv.target) {
                QColor dot = accent;
                dot.setAlpha(170);
                p.setPen(Qt::NoPen);
                p.setBrush(dot);
                p.drawEllipse(tile.center(), tile.width() * 0.11, tile.width() * 0.11);
            }
            if (cv.selected) {
                p.setBrush(Qt::NoBrush);
                p.setPen(QPen(Qt::white, 3));
                p.drawRoundedRect(tile, radius, radius);
            }
        }
    }

    if (ultimate) {
        for (int br = 0; br < 3; ++br)
            for (int bc = 0; bc < 3; ++bc) {
                const QRectF block = QRectF(l.x0 + bc * 3 * l.cell, l.y0 + br * 3 * l.cell, 3 * l.cell, 3 * l.cell)
                                         .adjusted(2, 2, -2, -2);
                const int owner = sub_.owner[br][bc];
                if (owner == 1 || owner == 2) {
                    QColor veil = ownerColor(owner);
                    veil.setAlpha(55);
                    p.setPen(Qt::NoPen);
                    p.setBrush(veil);
                    p.drawRoundedRect(block, 14, 14);
                    gui::CellView big;
                    big.text = owner == 1 ? "X" : "O";
                    big.owner = owner;
                    drawMark(p, block, big, 0.78, true, 0.85);
                } else if (owner == 3) {
                    p.setPen(Qt::NoPen);
                    p.setBrush(QColor(255, 255, 255, 25));
                    p.drawRoundedRect(block, 14, 14);
                }
                if (sub_.activeRow == br && sub_.activeCol == bc) {
                    p.setBrush(Qt::NoBrush);
                    p.setPen(QPen(accent, 3.5));
                    p.drawRoundedRect(block, 14, 14);
                }
            }
    }
}

void BoardWidget::paintColumn(QPainter& p, const Layout& l) {
    const double d = l.cell * 0.80;
    const QRectF boardRect(l.x0, l.y0, l.cols * l.cell, l.rows * l.cell);

    // discs first: they fall "behind" the blue board
    p.setPen(Qt::NoPen);
    for (int r = 0; r < l.rows; ++r)
        for (int c = 0; c < l.cols; ++c) {
            const gui::CellView& cv = cells_[r][c];
            if (cv.text.empty()) continue;
            QPointF ctr = cellRect(l, r, c).center();
            if (animating() && r == animRow_ && c == animCol_) {
                const double startY = l.y0 - l.cell * 0.5;
                ctr.setY(startY + (ctr.y() - startY) * animValue_);
            }
            // dark disc with the player's X or O drawn on it
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#0f1a30"));
            p.drawEllipse(ctr, d / 2, d / 2);
            const QRectF discBox(ctr.x() - d / 2, ctr.y() - d / 2, d, d);
            drawMark(p, discBox, cv, 0.85, true);
        }

    // board panel with circular holes
    QPainterPath path;
    path.setFillRule(Qt::OddEvenFill);
    path.addRoundedRect(boardRect.adjusted(-8, -8, 8, 8), 22, 22);
    for (int r = 0; r < l.rows; ++r)
        for (int c = 0; c < l.cols; ++c) path.addEllipse(cellRect(l, r, c).center(), d / 2, d / 2);
    QLinearGradient grad(boardRect.topLeft(), boardRect.bottomRight());
    grad.setColorAt(0.0, QColor("#2f6bff"));
    grad.setColorAt(1.0, QColor("#1b3fb8"));
    p.setPen(Qt::NoPen);
    p.setBrush(grad);
    p.drawPath(path);

    // winning discs
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(Qt::white, 4));
    for (int r = 0; r < l.rows; ++r)
        for (int c = 0; c < l.cols; ++c)
            if (cells_[r][c].highlight) p.drawEllipse(cellRect(l, r, c).center(), d / 2 + 2, d / 2 + 2);

    // ghost disc above the hovered column
    if (humanCanClick() && hoverCol_ >= 0) {
        const int who = session_->currentPlayer();
        const QPointF ctr(l.x0 + hoverCol_ * l.cell + l.cell / 2, l.y0 - l.cell * 0.5);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(15, 26, 48, 150));
        p.drawEllipse(ctr, d / 2, d / 2);
        gui::CellView ghost;
        ghost.text = session_->info().symbolLabel[who];  // "X" or "O"
        ghost.owner = who + 1;
        drawMark(p, QRectF(ctr.x() - d / 2, ctr.y() - d / 2, d, d), ghost, 0.85, true, 0.6);
    }
}
