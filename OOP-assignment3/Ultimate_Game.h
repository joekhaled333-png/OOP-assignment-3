#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <string>
#include <optional>
#include <memory>
#include <array>

class UltimateBoard : public bgf::Board<char> {
private:
    char blank_symbol = '.';
    char sub_boards[3][3][3][3];
    char main_board[3][3];
    int active_sub_r;
    int active_sub_c;

    bool check_3x3_win(const char grid[3][3], char sym) const;
    bool is_3x3_full(const char grid[3][3]) const;
    void sync_display_board();

public:
    UltimateBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};

class UltimateConsoleUI : public bgf::ConsoleUI<char> {
public:
    UltimateConsoleUI();
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
};

void play_ultimate_tic_tac_toe();
