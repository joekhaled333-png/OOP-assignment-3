#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

class TicTacToe5x5Board : public bgf::Board<char> {
    private:
        static const char blank_symbol = ' ';
        static const int MaxMoves = 24;

        int count3(char symbol) const;
        char opponent_symbol(char symbol) const;

    public:
        TicTacToe5x5Board();
        bool update_board(const bgf::Move<char>& move)override;

        bool is_win(const bgf::Player<char>& player) const override;

        bool is_lose(const bgf::Player<char>& player) const override;
        
        bool is_draw(const bgf::Player<char>& player) const override;
        
        bool game_is_over(const bgf::Player<char>& player) const override;

        std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class tictactoe5x5_ai_player : public bgf::Player<char> {
    public:
        tictactoe5x5_ai_player(const std::string& name, char symbol);
        std::optional<bgf::Move<char>> choose_move() override;
};

class tictactoe5x5_UI : public bgf::ConsoleUI<char> {
    public:
        tictactoe5x5_UI();
        std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
        std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
void play_FiveByFive();