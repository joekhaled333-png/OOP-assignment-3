#pragma once
#include "BoardGame_Framework.h"

class Four_in_a_row_board : public bgf::Board<char>
{
private:
    static constexpr char BLANK = ' ';

public:
    Four_in_a_row_board();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};

class Four_in_a_row_AIPlayer : public bgf::Player<char> {
private:
    char opp_symbol;
    bgf::Player<char> me_probe;
    bgf::Player<char> opp_probe;
    int search(bgf::Board<char>& b, int depth, int alpha, int beta, bool maximizing) const;
public:
    Four_in_a_row_AIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class Four_in_a_row_ConsoleUI : public bgf::ConsoleUI<char> {
public:
    Four_in_a_row_ConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

void play_four_in_a_row();