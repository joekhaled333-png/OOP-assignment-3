#include "GamePage.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

#include "BoardWidget.h"
#include "Theme.h"

namespace {

QString kindText(gui::Kind k) {
    switch (k) {
        case gui::Kind::Random: return "Computer - Random";
        case gui::Kind::Smart: return "Computer - Smart AI";
        default: return "Human";
    }
}

void repolish(QWidget* w) {
    w->style()->unpolish(w);
    w->style()->polish(w);
}

}  // namespace

GamePage::GamePage(QWidget* parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(20, 20, 20, 20);
    root->setSpacing(20);

    board_ = new BoardWidget;
    root->addWidget(board_, 1);

    auto* side = new QFrame;
    side->setObjectName("side");
    side->setFixedWidth(340);
    auto* sl = new QVBoxLayout(side);
    sl->setContentsMargins(20, 20, 20, 20);
    sl->setSpacing(12);

    title_ = new QLabel;
    title_->setWordWrap(true);
    sl->addWidget(title_);

    status_ = new QLabel;
    status_->setWordWrap(true);
    sl->addWidget(status_);

    hint_ = new QLabel;
    hint_->setWordWrap(true);
    sl->addWidget(hint_);

    sl->addSpacing(6);
    sl->addWidget(makePlayerCard(0));
    sl->addWidget(makePlayerCard(1));

    draws_ = new QLabel;
    draws_->setAlignment(Qt::AlignCenter);
    draws_->setStyleSheet("color:#8da2c0;");
    sl->addWidget(draws_);

    score_ = new QLabel;
    score_->setAlignment(Qt::AlignCenter);
    score_->setStyleSheet("font-size:18px;font-weight:700;");
    sl->addWidget(score_);

    pickBox_ = new QWidget;
    auto* pl = new QVBoxLayout(pickBox_);
    pl->setContentsMargins(0, 0, 0, 0);
    pickTitle_ = new QLabel;
    pickTitle_->setStyleSheet("color:#8da2c0;");
    pl->addWidget(pickTitle_);
    pickGrid_ = new QGridLayout;
    pickGrid_->setSpacing(6);
    pl->addLayout(pickGrid_);
    sl->addWidget(pickBox_);

    sl->addStretch(1);

    auto* row = new QHBoxLayout;
    auto* newBtn = new QPushButton("New game");
    newBtn->setObjectName("primary");
    auto* rulesBtn = new QPushButton("Rules");
    row->addWidget(newBtn, 1);
    row->addWidget(rulesBtn);
    sl->addLayout(row);

    auto* menuBtn = new QPushButton("Back to menu");
    sl->addWidget(menuBtn);
    root->addWidget(side);

    for (QPushButton* b : {newBtn, rulesBtn, menuBtn}) b->setFocusPolicy(Qt::NoFocus);

    connect(board_, &BoardWidget::cellClicked, this, &GamePage::onCell);
    connect(newBtn, &QPushButton::clicked, this, [this]() { restart(); });
    connect(rulesBtn, &QPushButton::clicked, this, [this]() {
        if (!session_) return;
        QMessageBox::information(this, QString::fromStdString(session_->info().title),
                                 QString::fromStdString(session_->info().rules));
    });
    connect(menuBtn, &QPushButton::clicked, this, [this]() {
        ++generation_;  // stop any computer move that is waiting
        emit backToMenu();
    });
}

QFrame* GamePage::makePlayerCard(int i) {
    auto* card = new QFrame;
    card->setObjectName("playerCard");
    auto* lay = new QHBoxLayout(card);
    lay->setContentsMargins(14, 10, 14, 10);
    lay->setSpacing(12);

    auto* dot = new QLabel(QString::fromUtf8("\xE2\x97\x8F"));  // black circle
    dot->setStyleSheet(QString("font-size:26px;color:%1;")
                           .arg(i == 0 ? theme::player1().name() : theme::player2().name()));
    lay->addWidget(dot);

    auto* box = new QVBoxLayout;
    box->setSpacing(0);
    name_[i] = new QLabel;
    name_[i]->setStyleSheet("font-weight:700;font-size:16px;");
    sub_[i] = new QLabel;
    sub_[i]->setStyleSheet("color:#8da2c0;font-size:12px;");
    box->addWidget(name_[i]);
    box->addWidget(sub_[i]);
    lay->addLayout(box, 1);

    wins_[i] = new QLabel("0");
    wins_[i]->setAlignment(Qt::AlignCenter);
    wins_[i]->setMinimumWidth(36);
    wins_[i]->setStyleSheet("font-size:26px;font-weight:800;");
    lay->addWidget(wins_[i]);

    card_[i] = card;
    return card;
}

void GamePage::begin(std::unique_ptr<gui::GameSession> session, const gui::PlayerSetup& p1,
                     const gui::PlayerSetup& p2) {
    session_ = std::move(session);
    setups_[0] = p1;
    setups_[1] = p2;
    winCount_[0] = winCount_[1] = drawCount_ = 0;

    const auto& info = session_->info();
    title_->setText(QString::fromStdString(info.title));
    title_->setStyleSheet(QString("font-size:22px;font-weight:800;color:%1;")
                              .arg(QString::fromStdString(info.accent)));

    board_->setSession(session_.get());
    buildPicker();
    restart();
    setFocus();
}

void GamePage::restart() {
    if (!session_) return;
    ++generation_;
    counted_ = false;
    session_->start(setups_[0], setups_[1]);
    board_->resetAnimation();
    refresh(false);
    scheduleComputer();
    setFocus();
}

void GamePage::buildPicker() {
    for (QPushButton* b : pickButtons_) {
        pickGrid_->removeWidget(b);
        b->deleteLater();
    }
    pickButtons_.clear();
    pickValues_.clear();

    const auto& info = session_->info();
    if (info.pick == gui::PickKind::None) {
        pickBox_->hide();
        return;
    }
    pickTitle_->setText(info.pick == gui::PickKind::Number ? "Choose a number (or press 1-9)"
                                                           : "Choose a letter (or type it)");
    // the board is not started yet, so build the buttons from fixed ranges
    const bool numbers = info.pick == gui::PickKind::Number;
    const int count = numbers ? 9 : 26;
    const int perRow = numbers ? 3 : 7;
    for (int i = 0; i < count; ++i) {
        const int value = numbers ? i + 1 : 'A' + i;
        auto* b = new QPushButton(numbers ? QString::number(value) : QString(QChar(value)));
        b->setProperty("pick", true);
        b->setCheckable(true);
        b->setFocusPolicy(Qt::NoFocus);
        b->setFixedSize(numbers ? 56 : 38, numbers ? 48 : 38);
        pickGrid_->addWidget(b, i / perRow, i % perRow);
        pickButtons_.push_back(b);
        pickValues_.push_back(value);
        connect(b, &QPushButton::clicked, this, [this, value]() {
            session_->setPick(value);
            refresh(false);
        });
    }
    pickBox_->show();
}

void GamePage::updatePicker() {
    if (pickButtons_.empty() || !session_) return;
    const auto options = session_->pickOptions();
    const bool myTurn = session_->outcome() == gui::Outcome::InProgress && session_->currentIsHuman();
    for (size_t i = 0; i < pickButtons_.size(); ++i) {
        bool enabled = false;
        for (const auto& o : options)
            if (o.value == pickValues_[i]) enabled = o.enabled;
        pickButtons_[i]->setEnabled(enabled && myTurn);
        pickButtons_[i]->setChecked(pickValues_[i] == session_->pick());
    }
}

void GamePage::updateCards() {
    const bool running = session_->outcome() == gui::Outcome::InProgress;
    for (int i = 0; i < 2; ++i) {
        name_[i]->setText(QString::fromStdString(session_->playerName(i)));
        sub_[i]->setText(QString::fromStdString(session_->info().symbolLabel[i]) + "  -  " +
                         kindText(setups_[i].kind));
        wins_[i]->setText(QString::number(winCount_[i]));
        card_[i]->setProperty("active", running && session_->currentPlayer() == i);
        repolish(card_[i]);
    }
    draws_->setText(QString("Draws: %1").arg(drawCount_));
}

void GamePage::refresh(bool animate) {
    if (!session_) return;
    board_->refresh(animate);

    const gui::Outcome outcome = session_->outcome();
    if (outcome != gui::Outcome::InProgress && !counted_) {
        counted_ = true;
        if (outcome == gui::Outcome::Player1Wins) ++winCount_[0];
        else if (outcome == gui::Outcome::Player2Wins) ++winCount_[1];
        else ++drawCount_;
    }

    status_->setText(QString::fromStdString(session_->statusText()));
    status_->setStyleSheet(
        outcome == gui::Outcome::InProgress
            ? "font-size:20px;font-weight:700;"
            : QString("font-size:24px;font-weight:800;color:%1;")
                  .arg(QString::fromStdString(session_->info().accent)));

    const QString err = QString::fromStdString(session_->message());
    hint_->setText(err.isEmpty() ? QString::fromStdString(session_->hint()) : err);
    hint_->setStyleSheet(err.isEmpty() ? "color:#8da2c0;" : "color:#ff8787;");

    const QString score = QString::fromStdString(session_->scoreText());
    score_->setText(score);
    score_->setVisible(!score.isEmpty());

    updateCards();
    updatePicker();
}

void GamePage::onCell(int row, int col) {
    if (!session_ || session_->outcome() != gui::Outcome::InProgress || !session_->currentIsHuman()) return;
    const bool changed = session_->click(row, col);
    refresh(changed);
    if (changed) scheduleComputer();
}

void GamePage::scheduleComputer() {
    if (!session_ || session_->outcome() != gui::Outcome::InProgress || session_->currentIsHuman()) return;
    const int gen = generation_;
    QTimer::singleShot(450, this, [this, gen]() {
        if (gen != generation_) return;  // new game or left the page in the meantime
        computerMove();
    });
}

void GamePage::computerMove() {
    if (!session_ || session_->outcome() != gui::Outcome::InProgress || session_->currentIsHuman()) return;
    const bool ok = session_->computerStep();
    refresh(ok);
    if (ok) scheduleComputer();  // computer vs computer keeps playing
}

void GamePage::keyPressEvent(QKeyEvent* e) {
    if (!session_) return QWidget::keyPressEvent(e);
    const auto kind = session_->info().pick;
    const int k = e->key();
    if (kind == gui::PickKind::Letter && k >= Qt::Key_A && k <= Qt::Key_Z) {
        session_->setPick(k);
        refresh(false);
    } else if (kind == gui::PickKind::Number && k >= Qt::Key_1 && k <= Qt::Key_9) {
        session_->setPick(k - Qt::Key_0);
        refresh(false);
    } else {
        QWidget::keyPressEvent(e);
    }
}
