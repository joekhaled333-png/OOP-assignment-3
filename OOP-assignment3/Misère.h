
#pragma once
 
#include "BoardGame_Framework.h" 
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <utility>
#include <random>

class MisereBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

public:
    MisereBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    };
class MisereSmartAI : public bgf::Player<char> {
int max_depth;
int minimax(bgf::Board<char>& b, int d, bool max_p, int a, int b_val);
public:
    MisereSmartAI(std::string name, char symbol, int depth = 9);
    std::optional<bgf::Move<char>> choose_move() override;
};
class MisereConsoleUI : public bgf::ConsoleUI<char> {
public:
    MisereConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
void run_misere_game();