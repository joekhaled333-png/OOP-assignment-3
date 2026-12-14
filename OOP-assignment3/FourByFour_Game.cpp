#include "FourByFour_Game.h"
#include <iostream>
#include <cmath>

FourByFourBoard::FourByFourBoard() : bgf::Board<char>(4, 4) {
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            board[r][c] = blank_symbol;
        }
    }

    board[0][0] = 'X'; board[0][1] = 'O'; board[0][2] = 'X'; board[0][3] = 'O';
    board[3][0] = 'O'; board[3][1] = 'X'; board[3][2] = 'O'; board[3][3] = 'X';
    n_moves = 0;
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    int src_packed = move.get_x();
    int dst_packed = move.get_y();
    char sym = move.get_symbol();

    int r1 = src_packed / 4;
    int c1 = src_packed % 4;
    int r2 = dst_packed / 4;
    int c2 = dst_packed % 4;

    if (r1 < 0 || r1 >= 4 || c1 < 0 || c1 >= 4) return false;
    if (r2 < 0 || r2 >= 4 || c2 < 0 || c2 >= 4) return false;

    if (board[r1][c1] != sym) return false;
    if (board[r2][c2] != blank_symbol) return false;

    int dr = std::abs(r1 - r2);
    int dc = std::abs(c1 - c2);
    if (dr + dc != 1) return false;

    board[r1][c1] = blank_symbol;
    board[r2][c2] = sym;
    n_moves++;
    return true;
}

bool FourByFourBoard::check_symbol_win(char sym) const {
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
        for (int c = 2; c < 4; ++c) {
            if (board[r][c] == sym && board[r + 1][c - 1] == sym && board[r + 2][c - 2] == sym)
                return true;
        }
    }

    return false;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    return check_symbol_win(player.get_symbol());
}

bool FourByFourBoard::is_lose(const bgf::Player<char>& player) const {
    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
    return check_symbol_win(opp);
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (check_symbol_win('X') || check_symbol_win('O')) return false;
    return n_moves >= 100;
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (board[r][c] == symbol) {
                for (int d = 0; d < 4; ++d) {
                    int nr = r + dr[d];
                    int nc = c + dc[d];
                    if (nr >= 0 && nr < 4 && nc >= 0 && nc < 4 && board[nr][nc] == blank_symbol) {
                        moves.emplace_back(r * 4 + c, nr * 4 + nc, symbol);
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

FourByFourConsoleUI::FourByFourConsoleUI() : bgf::ConsoleUI<char>(4) {
    display_message("Welcome to 4x4 Tic-Tac-Toe! Move adjacent tokens to align 3 in a row.");
}

void FourByFourConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    std::cout << "\n      0   1   2   3\n";
    std::cout << "    +---+---+---+---+\n";
    for (int r = 0; r < 4; ++r) {
        std::cout << "  " << r << " | ";
        for (int c = 0; c < 4; ++c) {
            std::cout << matrix[r][c] << " | ";
        }
        std::cout << "\n    +---+---+---+---+\n";
    }
}

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r1, c1, r2, c2;
    std::cout << "\nPlayer " << player.get_name() << " (" << player.get_symbol() << ")\n";
    std::cout << "Enter source (row col) and destination (row col) [0-3]: ";
    if (!(std::cin >> r1 >> c1 >> r2 >> c2)) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(r1 * 4 + c1, r2 * 4 + c2, player.get_symbol());
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    char symbols[2] = {'X', 'O'};

    for (int i = 0; i < 2; ++i) {
        std::string name;
        int choice;
        std::cout << "Enter Player " << (i + 1) << " (" << symbols[i] << ") name: ";
        std::cin >> name;
        std::cout << "Choose type (1: Human, 2: Random Computer): ";
        std::cin >> choice;

        if (choice == 2) {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        } else {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        }
    }
    return players;
}

void play_four_by_four_tic_tac_toe() {
    auto ui = std::make_unique<FourByFourConsoleUI>();
    auto board = std::make_unique<FourByFourBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> engine(std::move(board), players, std::move(ui));
    engine.run();
}
