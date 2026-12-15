// GamePage.h : the screen where a game is played (board on the left, info on the right).
#pragma once

#include <memory>
#include <vector>

#include <QWidget>

#include "GameSession.h"

class BoardWidget;
class QFrame;
class QKeyEvent;
class QGridLayout;
class QLabel;
class QPushButton;

class GamePage : public QWidget {
    Q_OBJECT
public:
    explicit GamePage(QWidget* parent = nullptr);

    void begin(std::unique_ptr<gui::GameSession> session, const gui::PlayerSetup& p1,
               const gui::PlayerSetup& p2);

signals:
    void backToMenu();

protected:
    void keyPressEvent(QKeyEvent* e) override;

private:
    QFrame* makePlayerCard(int index);
    void buildPicker();
    void restart();
    void refresh(bool animate);
    void updateCards();
    void updatePicker();
    void onCell(int row, int col);
    void scheduleComputer();
    void computerMove();

    BoardWidget* board_ = nullptr;
    QLabel* title_ = nullptr;
    QLabel* status_ = nullptr;
    QLabel* hint_ = nullptr;
    QLabel* score_ = nullptr;
    QLabel* draws_ = nullptr;
    QFrame* card_[2] = {nullptr, nullptr};
    QLabel* name_[2] = {nullptr, nullptr};
    QLabel* sub_[2] = {nullptr, nullptr};
    QLabel* wins_[2] = {nullptr, nullptr};

    QWidget* pickBox_ = nullptr;
    QLabel* pickTitle_ = nullptr;
    QGridLayout* pickGrid_ = nullptr;
    std::vector<QPushButton*> pickButtons_;
    std::vector<int> pickValues_;

    std::unique_ptr<gui::GameSession> session_;
    gui::PlayerSetup setups_[2];
    int winCount_[2] = {0, 0};
    int drawCount_ = 0;
    bool counted_ = false;
    int generation_ = 0;  // incremented to cancel pending computer timers
};
