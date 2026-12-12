#ifndef FOUR_BY_FOUR_GAME_H
#define FOUR_BY_FOUR_GAME_H

#include "BoardGame_Framework.h"
#include <vector>
#include <array>
#include <memory>
#include <optional>
#include <string>

class FourByFourBoard : public bgf::Board<char> {
private:
    char blank_symbol = '.';
    bool has_three_in_a_row(char sym) const;

public:
    FourByFourBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool check_symbol_win(char sym) const { return has_three_in_a_row(sym); }
};

class FourByFourAIPlayer : public bgf::Player<char> {
private:
    int max_depth;
    int evaluate_board(const FourByFourBoard& board, char ai_sym, char opp_sym) const;
    int minimax(FourByFourBoard& board, int depth, int alpha, int beta, bool is_maximizing, char ai_sym, char opp_sym);

public:
    FourByFourAIPlayer(const std::string& name, char symbol, int depth = 4);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourByFourConsoleUI();
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
};

#endif 
