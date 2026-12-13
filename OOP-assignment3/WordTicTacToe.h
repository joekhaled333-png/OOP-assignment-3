#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>
#include <string>
#include <unordered_set>
class word_tictactoe_board : public bgf::Board<char> {
    private:
        static const char blank_symbol = ' ';
        static const int MaxMoves = 9;
    
        std::unordered_set<std::string> dictionary;
        bool load_dictionary(const std::string& filename);
        bool has_valid_word() const;

    public:
        word_tictactoe_board();
        bool update_board(const bgf::Move<char>& move)override;

        bool is_win(const bgf::Player<char>& player) const override;
        
        bool is_draw(const bgf::Player<char>& player) const override;
        
};
class word_tictactoe_UI : public bgf::ConsoleUI<char> {
    public:
        word_tictactoe_UI();
        std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
        std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
void play_word_tic_tac_toe();