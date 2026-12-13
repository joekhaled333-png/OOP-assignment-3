#include "FourByFour_Game.h"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <limits>
#include <utility>


FourByFourBoard::FourByFourBoard() : bgf::Board<char>(4, 4) {
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            board[i][j] = blank_symbol;
        }
    }
    board[0][0] = 'O'; board[0][1] = 'X'; board[0][2] = 'O'; board[0][3] = 'X';
    board[3][0] = 'X'; board[3][1] = 'O'; board[3][2] = 'X'; board[3][3] = 'O';
    n_moves = 0;
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    auto src_opt = move.get_origin();
    if (!src_opt.has_value()) return false;

    int src_x = src_opt->first;
    int src_y = src_opt->second;
    int dst_x = move.get_x();
    int dst_y = move.get_y();
    char sym = move.get_symbol();

    if (src_x < 0 || src_x >= rows || src_y < 0 || src_y >= columns) return false;
    if (dst_x < 0 || dst_x >= rows || dst_y < 0 || dst_y >= columns) return false;

    if (board[src_x][src_y] != sym) return false;
    if (board[dst_x][dst_y] != blank_symbol) return false;

    int dx = std::abs(dst_x - src_x);
    int dy = std::abs(dst_y - src_y);
    if (dx + dy != 1) return false;

    board[src_x][src_y] = blank_symbol;
    board[dst_x][dst_y] = sym;
    n_moves++;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;
    auto src_opt = move.get_origin();
    if (!src_opt.has_value()) return false;

    int src_x = src_opt->first;
    int src_y = src_opt->second;
    int dst_x = move.get_x();
    int dst_y = move.get_y();

    board[src_x][src_y] = move.get_symbol();
    board[dst_x][dst_y] = blank_symbol;
    n_moves--;
    return true;
}

bool FourByFourBoard::has_three_in_a_row(char sym) const {
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == sym && board[r][c + 1] == sym && board[r][c + 2] == sym)
                return true;
        }
    }
    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r <= 1; ++r) {
            if (board[r][c] == sym && board[r + 1][c] == sym && board[r + 2][c] == sym)
                return true;
        }
    }
    for (int r = 0; r <= 1; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == sym && board[r + 1][c + 1] == sym && board[r + 2][c + 2] == sym)
                return true;
        }
    }
    for (int r = 0; r <= 1; ++r) {
        for (int c = 2; c <= 3; ++c) {
            if (board[r][c] == sym && board[r + 1][c - 1] == sym && board[r + 2][c - 2] == sym)
                return true;
        }
    }
    return false;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    return has_three_in_a_row(player.get_symbol());
}

bool FourByFourBoard::is_lose(const bgf::Player<char>& player) const {
    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
    return has_three_in_a_row(opp);
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (has_three_in_a_row('X') || has_three_in_a_row('O')) return false;
    if (n_moves >= 100) return true;
    return get_valid_moves(player.get_symbol()).empty();
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == symbol) {
                for (int d = 0; d < 4; ++d) {
                    int nr = r + dr[d];
                    int nc = c + dc[d];
                    if (nr >= 0 && nr < rows && nc >= 0 && nc < columns && board[nr][nc] == blank_symbol) {
                        moves.emplace_back(nr, nc, symbol, std::make_pair(r, c));
                    }
                }
            }
        }
    }
    return moves;
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}


FourByFourAIPlayer::FourByFourAIPlayer(const std::string& name, char symbol, int depth)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI), max_depth(depth) {}

int FourByFourAIPlayer::evaluate_board(const FourByFourBoard& board, char ai_sym, char opp_sym) const {
    if (board.check_symbol_win(ai_sym)) return 1000;
    if (board.check_symbol_win(opp_sym)) return -1000;

    int score = 0;
    auto matrix = board.get_display_matrix();
    int center_coords[4][2] = {{1,1}, {1,2}, {2,1}, {2,2}};
    for (auto& pt : center_coords) {
        if (matrix[pt[0]][pt[1]] == ai_sym) score += 15;
        else if (matrix[pt[0]][pt[1]] == opp_sym) score -= 15;
    }
    return score;
}

int FourByFourAIPlayer::minimax(FourByFourBoard& board, int depth, int alpha, int beta, bool is_maximizing, char ai_sym, char opp_sym) {
    if (board.check_symbol_win(ai_sym)) return 1000 + depth;
    if (board.check_symbol_win(opp_sym)) return -1000 - depth;
    if (depth == 0) return evaluate_board(board, ai_sym, opp_sym);

    char current_sym = is_maximizing ? ai_sym : opp_sym;
    auto moves = board.get_valid_moves(current_sym);
    if (moves.empty()) return 0;

    if (is_maximizing) {
        int best_val = std::numeric_limits<int>::min();
        for (const auto& m : moves) {
            board.update_board(m);
            int val = minimax(board, depth - 1, alpha, beta, false, ai_sym, opp_sym);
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
            int val = minimax(board, depth - 1, alpha, beta, true, ai_sym, opp_sym);
            board.undo_move(m);
            best_val = std::min(best_val, val);
            beta = std::min(beta, best_val);
            if (beta <= alpha) break;
        }
        return best_val;
    }
}

std::optional<bgf::Move<char>> FourByFourAIPlayer::choose_move() {
    auto cloned_base = boardPtr->clone();
    auto* sim_board = dynamic_cast<FourByFourBoard*>(cloned_base.get());
    if (!sim_board) return std::nullopt;

    char ai_sym = get_symbol();
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';
    auto moves = sim_board->get_valid_moves(ai_sym);
    if (moves.empty()) return std::nullopt;

    bgf::Move<char> best_move = moves[0];
    int best_val = std::numeric_limits<int>::min();

    for (const auto& m : moves) {
        sim_board->update_board(m);
        int move_val = minimax(*sim_board, max_depth - 1, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false, ai_sym, opp_sym);
        sim_board->undo_move(m);

        if (move_val > best_val) {
            best_val = move_val;
            best_move = m;
        }
    }
    return best_move;
}


FourByFourConsoleUI::FourByFourConsoleUI() : bgf::ConsoleUI<char>(3) {
    display_message("Welcome to 4x4 Moving Tic-Tac-Toe! Align 3 tokens to win.");
}

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int from_x, from_y, to_x, to_y;
    std::cout << "\nPlayer " << player.get_name() << " (" << player.get_symbol() << ")\n";
    std::cout << "Enter source (row col) and destination (row col) [0-3]: ";
    if (!(std::cin >> from_x >> from_y >> to_x >> to_y)) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(to_x, to_y, player.get_symbol(), std::make_pair(from_x, from_y));
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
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
            players[i] = std::make_shared<FourByFourAIPlayer>(name, symbols[i], 4);
        } else {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        }
    }
    return players;
}
