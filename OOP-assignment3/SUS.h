#pragma once
#include "BoardGame_Framework.h"
class SUS_board : public bgf::Board<char>
{
private:
    static constexpr char BLANK = ' ';
    int scoreS = 0;
    int scoreU = 0;
    std::vector<std::pair<int, int>> history;

public:
    SUS_board();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    int get_score(char symbol) const;
};

class SUS_AIPlayer : public bgf::Player<char> {
private:
    char opp_symbol;
    int search(SUS_board& b, int alpha, int beta, bool maximizing) const;
public:
    SUS_AIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class SUS_ConsoleUI : public bgf::ConsoleUI<char> {
public:
    SUS_ConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_SUS();