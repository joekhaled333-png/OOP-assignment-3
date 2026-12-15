#include "5x5_Tic_Tac_Toe.h"
#include <iostream>
#include <limits>
#include <utility>
#include <vector>

namespace {

char simple_opp(char symbol) {
    return (symbol == 'X') ? 'O' : 'X';
}

int simple_count3(const std::vector<std::vector<char>>& g, char symbol) {
    int three = 0;
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j <= 2; j++) {
            if (g[i][j] == symbol && g[i][j + 1] == symbol && g[i][j + 2] == symbol) {
                three++;
            }
        }
    }
    for (int j = 0; j < 5; j++) {
        for (int i = 0; i <= 2; i++) {
            if (g[i][j] == symbol && g[i + 1][j] == symbol && g[i + 2][j] == symbol) {
                three++;
            }
        }
    }
    for (int i = 0; i <= 2; i++) {
        for (int j = 0; j <= 2; j++) {
            if (g[i][j] == symbol && g[i + 1][j + 1] == symbol && g[i + 2][j + 2] == symbol) {
                three++;
            }
        }
    }
    for (int i = 0; i <= 2; i++) {
        for (int j = 2; j < 5; j++) {
            if (g[i][j] == symbol && g[i + 1][j - 1] == symbol && g[i + 2][j - 2] == symbol) {
                three++;
            }
        }
    }
    return three;
}

} // namespace

TicTacToe5x5Board::TicTacToe5x5Board() : bgf::Board<char>(5, 5, blank_symbol) {}
char TicTacToe5x5Board::opponent_symbol(char symbol) const {
    return (symbol == 'X') ? 'O' : 'X';
}
int TicTacToe5x5Board::count3(char symbol) const {
    int three = 0;
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j <= 2; j++) {
            if (board[i][j] == symbol &&
                board[i][j+1] == symbol &&
                board[i][j+2] == symbol) {
                three++;
            }
        }
    }
    for (int j = 0; j < columns; j++) {
        for (int i = 0; i <= 2; i++) {
            if (board[i][j] == symbol &&
                board[i+1][j] == symbol &&
                board[i+2][j] == symbol) {
                three++;
            }
        }
    }
    for (int i = 0; i <= 2; i++) {
        for (int j = 0; j <= 2; j++) {
            if (board[i][j] == symbol &&
                board[i+1][j+1] == symbol &&
                board[i+2][j+2] == symbol) {
                three++;
            }
        }
    }
    for (int i = 0; i <= 2; i++) {
        for (int j = 2; j < 5; j++) {
            if (board[i][j] == symbol &&
                board[i+1][j-1] == symbol &&
                board[i+2][j-2] == symbol) {
                three++;
            }
        }
    }
    return three;
}
bool TicTacToe5x5Board::update_board(const bgf::Move<char>& move) {
    if (n_moves >=MaxMoves) {
        return false;
    }
    int x = move.get_x();
    int y = move.get_y(); 
    char s = move.get_symbol();

    if (x < 0 || x >= 5 || y < 0 || y >= 5 || board[x][y] != blank_symbol) {
        return false;
    }
    board[x][y] = s;
    n_moves++;
    return true;
}
bool TicTacToe5x5Board ::is_win(const bgf::Player<char>& player) const {
    if (n_moves < MaxMoves){
        return false ;
    }
    char P_symbol = player.get_symbol();
    char O_symbol = opponent_symbol(P_symbol);

    return count3(P_symbol) > count3(O_symbol); 

}
bool TicTacToe5x5Board ::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < MaxMoves){
        return false ;
    }
    char P_symbol = player.get_symbol();
    char O_symbol = opponent_symbol(P_symbol);

    return count3(P_symbol) < count3(O_symbol);

}
bool TicTacToe5x5Board ::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < MaxMoves){
        return false ;
    }
    char P_symbol = player.get_symbol();
    char O_symbol = opponent_symbol(P_symbol);

    return count3(P_symbol) == count3(O_symbol);
}
bool TicTacToe5x5Board ::game_is_over(const bgf::Player<char>& player) const {
    return n_moves >= MaxMoves || is_draw(player) || is_lose(player) || is_win(player);

}
std::vector<bgf::Move<char>> TicTacToe5x5Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= MaxMoves) {
        return moves;
    }
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == blank_symbol) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

tictactoe5x5_ai_player::tictactoe5x5_ai_player(const std::string& name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

std::optional<bgf::Move<char>> tictactoe5x5_ai_player::choose_move() {
    const auto* b = get_board_ptr();
    if (!b || b->get_n_moves() >= 24) {
        return std::nullopt;
    }

    const auto& grid = b->get_board_matrix();
    char ai = get_symbol();
    char opp = simple_opp(ai);

    int best_score = std::numeric_limits<int>::min();
    std::pair<int, int> best_cell = {-1, -1};

    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (grid[r][c] != ' ') continue;

            auto after_ai = grid;
            after_ai[r][c] = ai;
            int my_threes = simple_count3(after_ai, ai);
            int opp_threes_now = simple_count3(after_ai, opp);

            int opp_best_next = opp_threes_now;
            for (int nr = 0; nr < 5; ++nr) {
                for (int nc = 0; nc < 5; ++nc) {
                    if (after_ai[nr][nc] == ' ') {
                        auto after_opp = after_ai;
                        after_opp[nr][nc] = opp;
                        int t = simple_count3(after_opp, opp);
                        if (t > opp_best_next) {
                            opp_best_next = t;
                        }
                    }
                }
            }

            int pos_bonus = (r == 2 && c == 2) ? 8 : ((r >= 1 && r <= 3 && c >= 1 && c <= 3) ? 3 : 0);
            int score = (my_threes * 100) - (opp_best_next * 90) + pos_bonus;

            if (score > best_score) {
                best_score = score;
                best_cell = {r, c};
            }
        }
    }

    if (best_cell.first == -1) {
        return std::nullopt;
    }
    return bgf::Move<char>(best_cell.first, best_cell.second, ai);
}

tictactoe5x5_UI::tictactoe5x5_UI() :bgf::ConsoleUI<char>(3){}
std::array<std::shared_ptr<bgf::Player<char>>,2> tictactoe5x5_UI::setup_players() {
    std::string name1 = prompt_player_name("player 1 (x)");
    bgf::PlayerType type1 = prompt_player_type("player 1 (x)");

    std::shared_ptr<bgf::Player<char>> p1;
    if (type1 == bgf::PlayerType::RANDOM) {
        p1 = std::make_shared<bgf::RandomPlayer<char>>(name1, 'X');
    } else if (type1 == bgf::PlayerType::AI) {
        p1 = std::make_shared<tictactoe5x5_ai_player>(name1, 'X');
    } else {
        p1 = std::make_shared<bgf::Player<char>>(name1, 'X', type1);
    }

    std::string name2 = prompt_player_name("player 2 (o)");
    bgf::PlayerType type2 = prompt_player_type("player 2 (o)");
    std::shared_ptr<bgf::Player<char>> p2;

    if (type2 == bgf::PlayerType::RANDOM) {
        p2 = std::make_shared<bgf::RandomPlayer<char>>(name2, 'O');
    } else if (type2 == bgf::PlayerType::AI) {
        p2 = std::make_shared<tictactoe5x5_ai_player>(name2, 'O');
    } else {
        p2 = std::make_shared<bgf::Player<char>>(name2, 'O', type2);
    }
    
    return { p1, p2 };

}
std::optional<bgf::Move<char>> tictactoe5x5_UI::get_human_move(const bgf::Player<char>& player) {
    int row = 0, col = 0;

    while (true) {
        std::cout << player.get_name() << " (" << player.get_symbol()
                  << ") enter row and col (0..4): ";

        if (std::cin >> row >> col) {
            return bgf::Move<char>(row, col, player.get_symbol());
        }

        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two integers.\n";
    }
}

void play_FiveByFive() {
    auto ui = std::make_shared<tictactoe5x5_UI>();
    auto board = std::make_shared<TicTacToe5x5Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}