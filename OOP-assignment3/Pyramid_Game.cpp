#include "Pyramid_Game.h"
#include <iostream>
#include <algorithm>
#include <limits>

PyramidBoard::PyramidBoard() : bgf::Board<char>(3, 5) {
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (is_valid_cell(r, c)) {
                board[r][c] = blank_symbol;
            } else {
                board[r][c] = invalid_symbol;
            }
        }
    }
    n_moves = 0;
}

bool PyramidBoard::is_valid_cell(int r, int c) const {
    if (r == 0) return c == 2;
    if (r == 1) return (c >= 1 && c <= 3);
    if (r == 2) return (c >= 0 && c <= 4);
    return false;
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    char sym = move.get_symbol();

    if (!is_valid_cell(r, c)) return false;
    if (board[r][c] != blank_symbol) return false;

    board[r][c] = sym;
    n_moves++;
    return true;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();

    if (!is_valid_cell(r, c)) return false;
    board[r][c] = blank_symbol;
    n_moves--;
    return true;
}

bool PyramidBoard::check_symbol_win(char sym) const {
    if (board[0][2] == sym && board[1][2] == sym && board[2][2] == sym)
        return true;

    if (board[1][1] == sym && board[1][2] == sym && board[1][3] == sym)
        return true;

    for (int c = 0; c <= 2; ++c) {
        if (board[2][c] == sym && board[2][c + 1] == sym && board[2][c + 2] == sym)
            return true;
    }

    if (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym)
        return true;

    if (board[0][2] == sym && board[1][3] == sym && board[2][4] == sym)
        return true;

    return false;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    return check_symbol_win(player.get_symbol());
}

bool PyramidBoard::is_lose(const bgf::Player<char>& player) const {
    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
    return check_symbol_win(opp);
}

bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    if (check_symbol_win('X') || check_symbol_win('O')) return false;
    return n_moves >= 9;
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (is_valid_cell(r, c) && board[r][c] == blank_symbol) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}

PyramidAIPlayer::PyramidAIPlayer(const std::string& name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

int PyramidAIPlayer::minimax(PyramidBoard& board, int depth, int alpha, int beta, bool is_maximizing, char ai_sym, char opp_sym) {
    if (board.check_symbol_win(ai_sym)) return 100 - depth;
    if (board.check_symbol_win(opp_sym)) return -100 + depth;
    if (board.n_moves >= 9) return 0;

    char current_sym = is_maximizing ? ai_sym : opp_sym;
    auto moves = board.get_valid_moves(current_sym);
    if (moves.empty()) return 0;

    if (is_maximizing) {
        int best_val = std::numeric_limits<int>::min();
        for (const auto& m : moves) {
            board.update_board(m);
            int val = minimax(board, depth + 1, alpha, beta, false, ai_sym, opp_sym);
            board.undo_move(m);
            best_val = std::max(best_val, val);
            alpha = std::max(alpha, best_val);
            if (beta <= alpha) break;
        }
        return best_val;
    } else {
        int best_val = std::numeric_limits<int>::max();
        for (const auto& m : moves) {
            board.update_board(m);
            int val = minimax(board, depth + 1, alpha, beta, true, ai_sym, opp_sym);
            board.undo_move(m);
            best_val = std::min(best_val, val);
            beta = std::min(beta, best_val);
            if (beta <= alpha) break;
        }
        return best_val;
    }
}

std::optional<bgf::Move<char>> PyramidAIPlayer::choose_move() {
    auto cloned_base = boardPtr->clone();
    auto* sim_board = dynamic_cast<PyramidBoard*>(cloned_base.get());
    if (!sim_board) return std::nullopt;

    char ai_sym = get_symbol();
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';
    auto moves = sim_board->get_valid_moves(ai_sym);
    if (moves.empty()) return std::nullopt;

    bgf::Move<char> best_move = moves[0];
    int best_val = std::numeric_limits<int>::min();

    for (const auto& m : moves) {
        sim_board->update_board(m);
        int move_val = minimax(*sim_board, 0, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false, ai_sym, opp_sym);
        sim_board->undo_move(m);

        if (move_val > best_val) {
            best_val = move_val;
            best_move = m;
        }
    }
    return best_move;
}

PyramidConsoleUI::PyramidConsoleUI() : bgf::ConsoleUI<char>(3) {
    display_message("Welcome to Pyramid Tic-Tac-Toe! Align 3 symbols to win.");
}

void PyramidConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    std::cout << "\n        0   1   2   3   4\n";
    std::cout << "              +---+\n";
    std::cout << "      0       | " << matrix[0][2] << " |\n";
    std::cout << "          +---+---+---+\n";
    std::cout << "      1   | " << matrix[1][1] << " | " << matrix[1][2] << " | " << matrix[1][3] << " |\n";
    std::cout << "      +---+---+---+---+---+\n";
    std::cout << "      2 | " << matrix[2][0] << " | " << matrix[2][1] << " | " << matrix[2][2] << " | " << matrix[2][3] << " | " << matrix[2][4] << " |\n";
    std::cout << "      +---+---+---+---+---+\n";
}

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r, c;
    std::cout << "\nPlayer " << player.get_name() << " (" << player.get_symbol() << ")\n";
    std::cout << "Enter row and column (e.g., 0 2, 1 1..3, 2 0..4): ";
    if (!(std::cin >> r >> c)) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(r, c, player.get_symbol());
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    char symbols[2] = {'X', 'O'};

    for (int i = 0; i < 2; ++i) {
        std::string name;
        int choice;
        std::cout << "Enter Player " << (i + 1) << " (" << symbols[i] << ") name: ";
        std::cin >> name;
        std::cout << "Choose type (1: Human, 2: Random Computer, 3: Smart AI): ";
        std::cin >> choice;

        if (choice == 2) {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        } else if (choice == 3) {
            players[i] = std::make_shared<PyramidAIPlayer>(name, symbols[i]);
        } else {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        }
    }
    return players;
}
