#pragma once
#include "BoardGame_Framework.h"
#include <vector>
#include <memory>
#include <optional>
#include <array>
class Diamond_board : public bgf::Board<char> {
    private:
    int size = 5;
    char empty_cell = '.';
    char outside_cell = '#';
   std::vector<std::vector<char>> grid;
   bool is_inside(int r, int c) const;
   
    public:
    Diamond_board();
     bool update_board(const bgf::Move<char>& move) override;
     bool is_win(const bgf::Player<char>& player) const override;
     bool is_draw(const bgf::Player<char>& player) const override;
     bool game_is_over(const bgf::Player<char>& player) const override;
     bool undo_move(const bgf::Move<char>& move) override;
     std::unique_ptr<bgf::Board<char>> clone() const override;
     std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    
};
class Diamond_Smart_AI : public bgf::Player<char> {
private:
    int max_depth;

    char opponent_symbol() const;
    int evaluate_board(const bgf::Board<char>& b) const;
    int minimax(bgf::Board<char>& b, int depth, bool is_maximizing, int alpha, int beta);

public:
    Diamond_Smart_AI(std::string name, char symbol, int depth = 5);
    std::optional<bgf::Move<char>> choose_move() override;
};
class Diamond_UI : public bgf::ConsoleUI<char>{
 public:   
Diamond_UI();
std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
void run_diamond_game();