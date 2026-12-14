#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <string>
#include <optional>
#include <memory>
#include <array>

class FourByFourBoard : public bgf::Board<char> {
private:
    char blank_symbol = '.';

    bool check_symbol_win(char sym) const;

public:
    FourByFourBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};

class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourByFourConsoleUI();
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
};

void play_four_by_four_tic_tac_toe();

#endif 
