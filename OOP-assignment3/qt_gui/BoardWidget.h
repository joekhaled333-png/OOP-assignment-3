// BoardWidget.h : custom-painted board. It only draws what GameSession::view() says
// and reports clicks; it knows nothing about the rules of any game.
#pragma once

#include <vector>

#include <QPointF>
#include <QRectF>
#include <QWidget>

#include "GameSession.h"

class QPainter;
class QVariantAnimation;

class BoardWidget : public QWidget {
    Q_OBJECT
public:
    explicit BoardWidget(QWidget* parent = nullptr);

    void setSession(gui::GameSession* session);  // not owned
    void refresh(bool animate);                  // re-read the session and repaint
    void resetAnimation();

    QSize minimumSizeHint() const override { return QSize(360, 360); }
    QSize sizeHint() const override { return QSize(640, 640); }

signals:
    void cellClicked(int row, int col);

protected:
    void paintEvent(QPaintEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void leaveEvent(QEvent*) override;

private:
    struct Layout {
        double x0 = 0, y0 = 0, cell = 10;
        int rows = 0, cols = 0;
    };

    Layout computeLayout() const;
    QRectF cellRect(const Layout& l, int r, int c) const;
    bool hitTest(const QPointF& pt, int& row, int& col) const;
    bool humanCanClick() const;
    bool animating() const;

    void paintGrid(QPainter& p, const Layout& l);
    void paintColumn(QPainter& p, const Layout& l);
    void drawMark(QPainter& p, const QRectF& tile, const gui::CellView& cv, double scale,
                  bool vectorMarks, double opacity = 1.0);

    gui::GameSession* session_ = nullptr;
    std::vector<std::vector<gui::CellView>> cells_;
    gui::SubBoardInfo sub_;
    std::optional<std::pair<int, int>> last_;

    int hoverRow_ = -1, hoverCol_ = -1;
    int animRow_ = -1, animCol_ = -1;
    double animValue_ = 1.0;
    QVariantAnimation* anim_ = nullptr;
};
