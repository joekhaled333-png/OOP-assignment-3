#include "MenuPage.h"

#include <QAbstractButton>
#include <QEvent>
#include <QGridLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QScrollArea>
#include <QVBoxLayout>

#include "GameSession.h"
#include "Theme.h"

namespace {

// One clickable card. Painted by hand so we control the look completely.
class GameCard : public QAbstractButton {
public:
    explicit GameCard(const gui::GameInfo& info, QWidget* parent = nullptr)
        : QAbstractButton(parent),
          title_(QString::fromStdString(info.title)),
          tagline_(QString::fromStdString(info.tagline)),
          glyph_(QString::fromStdString(info.glyph)),
          accent_(QString::fromStdString(info.accent)) {
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover, true);
        setMinimumSize(250, 150);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    QSize sizeHint() const override { return QSize(280, 160); }

protected:
    bool event(QEvent* e) override {
        if (e->type() == QEvent::HoverEnter || e->type() == QEvent::HoverLeave) update();
        return QAbstractButton::event(e);
    }

    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const bool hot = underMouse();
        const QRectF r = QRectF(rect()).adjusted(2, 2, -2, -2);

        QLinearGradient g(r.topLeft(), r.bottomRight());
        QColor top = accent_;
        top.setAlpha(hot ? 70 : 38);
        g.setColorAt(0.0, top);
        g.setColorAt(1.0, theme::panel());
        p.setPen(QPen(hot ? accent_ : QColor("#243352"), hot ? 2.5 : 1.5));
        p.setBrush(g);
        p.drawRoundedRect(r, 18, 18);

        // glyph badge
        const QRectF badge(r.left() + 18, r.top() + 18, 64, 64);
        QColor badgeFill = accent_;
        badgeFill.setAlpha(45);
        p.setPen(Qt::NoPen);
        p.setBrush(badgeFill);
        p.drawRoundedRect(badge, 16, 16);

        QFont gf = font();
        gf.setBold(true);
        gf.setPixelSize(glyph_.size() > 2 ? 20 : 30);
        p.setFont(gf);
        p.setPen(accent_);
        p.drawText(badge, Qt::AlignCenter, glyph_);

        // title + tagline
        QFont tf = font();
        tf.setBold(true);
        tf.setPixelSize(18);
        p.setFont(tf);
        p.setPen(theme::text());
        p.drawText(QRectF(r.left() + 18, r.top() + 92, r.width() - 36, 26), Qt::AlignLeft | Qt::AlignVCenter,
                   title_);

        QFont sf = font();
        sf.setPixelSize(13);
        p.setFont(sf);
        p.setPen(theme::muted());
        p.drawText(QRectF(r.left() + 18, r.top() + 118, r.width() - 36, 36),
                   Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, tagline_);

        if (isDown()) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0, 0, 0, 50));
            p.drawRoundedRect(r, 18, 18);
        }
    }

private:
    QString title_, tagline_, glyph_;
    QColor accent_;
};

}  // namespace

MenuPage::MenuPage(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(40, 32, 40, 24);
    root->setSpacing(6);

    auto* title = new QLabel("Tic-Tac-Toe Arcade");
    title->setStyleSheet("font-size:38px;font-weight:800;");
    root->addWidget(title);

    const auto games = gui::allGames();
    auto* subtitle = new QLabel(QString("%1 games, one framework. Pick a game to start.").arg(games.size()));
    subtitle->setStyleSheet("font-size:16px;color:#8da2c0;");
    root->addWidget(subtitle);
    root->addSpacing(16);

    auto* area = new QScrollArea;
    area->setWidgetResizable(true);
    auto* holder = new QWidget;
    auto* grid = new QGridLayout(holder);
    grid->setContentsMargins(0, 0, 8, 0);
    grid->setSpacing(18);

    const int columns = 3;
    int i = 0;
    for (const auto& g : games) {
        auto* card = new GameCard(g);
        const QString id = QString::fromStdString(g.id);
        connect(card, &QAbstractButton::clicked, this, [this, id]() { emit gameChosen(id); });
        grid->addWidget(card, i / columns, i % columns);
        ++i;
    }
    for (int c = 0; c < columns; ++c) grid->setColumnStretch(c, 1);
    grid->setRowStretch(i / columns + 1, 1);

    area->setWidget(holder);
    root->addWidget(area, 1);
}
