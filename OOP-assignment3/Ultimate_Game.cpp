#include "Ultimate_Game.h"
#include <iostream>

UltimateBoard::UltimateBoard() : bgf::Board<char>(9, 9), active_sub_r(-1), active_sub_c(-1) {
    for (int sr = 0; sr < 3; ++sr) {
        for (int sc = 0; sc < 3; ++sc) {
            main_board[sr][sc] = blank_symbol;
            for (int r = 0; r < 3; ++r) {
                for (int c = 0; c < 3; ++c) {
                    sub_boards[sr][sc][r][c] = blank_symbol;
                }
            }
        }
    }
    n_moves = 0;
    sync_display_board();
}

void UltimateBoard::sync_display_board() {
    for (int r = 0; r < 9; ++r) {
        for (int c = 0; c < 9; ++c) {
            board[r][c] = sub_boards[r / 3][c / 3][r % 3][c % 3];
        }
    }
}

bool UltimateBoard::check_3x3_win(const char grid[3][3], char sym) const {
    for (int i = 0; i < 3; ++i) {
        if (grid[i][0] == sym && grid[i][1] == sym && grid[i][2] == sym) return true;
        if (grid[0][i] == sym && grid[1][i] == sym && grid[2][i] == sym) return true;
    }
    if (grid[0][0] == sym && grid[1][1] == sym && grid[2][2] == sym) return true;
    if (grid[0][2] == sym && grid[1][1] == sym && grid[2][0] == sym) return true;
    return false;
}

bool UltimateBoard::is_3x3_full(const char grid[3][3]) const {
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (grid[r][c] == blank_symbol) return false;
        }
    }
    return true;
}

bool UltimateBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    char sym = move.get_symbol();

    if (r < 0 || r >= 9 || c < 0 || c >= 9) return false;

    int sr = r / 3;
    int sc = c / 3;
    int lr = r % 3;
    int lc = c % 3;

    if (active_sub_r != -1 && (sr != active_sub_r || sc != active_sub_c)) {
        return false;
    }

    if (main_board[sr][sc] != blank_symbol) return false;
    if (sub_boards[sr][sc][lr][lc] != blank_symbol) return false;

    sub_boards[sr][sc][lr][lc] = sym;
    n_moves++;

    if (check_3x3_win(sub_boards[sr][sc], sym)) {
        main_board[sr][sc] = sym;
    } else if (is_3x3_full(sub_boards[sr][sc])) {
        main_board[sr][sc] = 'D';
    }

    if (main_board[lr][lc] == blank_symbol) {
        active_sub_r = lr;
        active_sub_c = lc;
    } else {
        active_sub_r = -1;
        active_sub_c = -1;
    }

    sync_display_board();
    return true;
}

bool UltimateBoard::is_win(const bgf::Player<char>& player) const {
    return check_3x3_win(main_board, player.get_symbol());
}

bool UltimateBoard::is_lose(const bgf::Player<char>& player) const {
    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
    return check_3x3_win(main_board, opp);
}

bool UltimateBoard::is_draw(const bgf::Player<char>& player) const {
    if (check_3x3_win(main_board, 'X') || check_3x3_win(main_board, 'O')) return false;
    for (int sr = 0; sr < 3; ++sr) {
        for (int sc = 0; sc < 3; ++sc) {
            if (main_board[sr][sc] == blank_symbol) return false;
        }
    }
    return true;
}

std::vector<bgf::Move<char>> UltimateBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    int start_sr = (active_sub_r != -1) ? active_sub_r : 0;
    int end_sr   = (active_sub_r != -1) ? active_sub_r : 2;
    int start_sc = (active_sub_c != -1) ? active_sub_c : 0;
    int end_sc   = (active_sub_c != -1) ? active_sub_c : 2;

    for (int sr = start_sr; sr <= end_sr; ++sr) {
        for (int sc = start_sc; sc <= end_sc; ++sc) {
            if (main_board[sr][sc] != blank_symbol) continue;
            for (int lr = 0; lr < 3; ++lr) {
                for (int lc = 0; lc < 3; ++lc) {
                    if (sub_boards[sr][sc][lr][lc] == blank_symbol) {
                        moves.emplace_back(sr * 3 + lr, sc * 3 + lc, symbol);
                    }
                }
            }
        }
    }
    return moves;
}

std::unique_ptr<bgf::Board<char>> UltimateBoard::clone() const {
    return std::make_unique<UltimateBoard>(*this);
}

UltimateConsoleUI::UltimateConsoleUI() : bgf::ConsoleUI<char>(9) {
    display_message("Welcome to Ultimate Tic-Tac-Toe! Win 3 sub-boards in a row to win.");
}

void UltimateConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    std::cout << "\n      0 1 2   3 4 5   6 7 8\n";
    std::cout << "    +-------+-------+-------+\n";
    for (int r = 0; r < 9; ++r) {
        std::cout << "  " << r << " | ";
        for (int c = 0; c < 9; ++c) {
            std::cout << matrix[r][c] << " ";
            if (c == 2 || c == 5) std::cout << "| ";
        }
        std::cout << "|\n";
        if (r == 2 || r == 5 || r == 8) {
            std::cout << "    +-------+-------+-------+\n";
        }
    }
}

std::optional<bgf::Move<char>> UltimateConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r, c;
    std::cout << "\nPlayer " << player.get_name() << " (" << player.get_symbol() << ")\n";
    std::cout << "Enter global row and column [0-8]: ";
    if (!(std::cin >> r >> c)) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(r, c, player.get_symbol());
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> UltimateConsoleUI::setup_players() {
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

void play_ultimate_tic_tac_toe() {
    auto ui = std::make_unique<UltimateConsoleUI>();
    auto board = std::make_unique<UltimateBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> engine(std::move(board), players, std::move(ui));
    engine.run();
}
