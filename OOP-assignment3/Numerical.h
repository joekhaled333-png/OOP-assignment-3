#pragma once
#include "BoardGame_Framework.h"
#include<vector>
class Numerical_board : public bgf::Board<int> {
    private:
    bool used_numbers[10];
    public:
    Numerical_board();
    bool update_board(const bgf::Move<int>& move) override;

    bool is_win(const bgf::Player<int>& player) const override;

    bool is_draw(const bgf::Player<int>& player) const override;
    bool game_is_over(const bgf::Player<int>& player) const override;
    

};
class Numerical_UI : public bgf::ConsoleUI<int>{
 public:   
Numerical_UI();
std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};
void play_Numerical();