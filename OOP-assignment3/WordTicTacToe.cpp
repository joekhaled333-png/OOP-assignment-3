#include "WordTicTacToe.h"
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <utility>
#include <vector>

namespace {

bool forms_dictionary_word(const std::vector<std::vector<char>>& g,
                           const std::unordered_set<std::string>& dict) {
    auto ok = [&](char a, char b, char c) {
        if (a == ' ' || b == ' ' || c == ' ') return false;
        std::string w = {a, b, c};
        return dict.find(w) != dict.end();
    };

    for (int i = 0; i < 3; ++i) {
        if (ok(g[i][0], g[i][1], g[i][2]) || ok(g[0][i], g[1][i], g[2][i])) return true;
    }
    return ok(g[0][0], g[1][1], g[2][2]) || ok(g[0][2], g[1][1], g[2][0]);
}

} // namespace

word_tictactoe_board::word_tictactoe_board() : bgf::Board<char>(3, 3, blank_symbol) {
    if (!load_dictionary("dic.txt")) {
        std::cerr << "Failed to load dictionary." << std::endl;
    }
}

bool word_tictactoe_board::load_dictionary(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) return false;

    dictionary.clear();
    std::string word;
    while (file >> word) {
        if (word.length() == 3) {
            bool all_alpha = true;
            for (char& ch : word) {
                unsigned char uch = static_cast<unsigned char>(ch);
                if (!std::isalpha(uch)) {
                    all_alpha = false;
                    break;
                }
                ch = static_cast<char>(std::toupper(uch));
            }
            if (all_alpha) dictionary.insert(word);
        }
    }
    return !dictionary.empty();
}

bool word_tictactoe_board::has_valid_word() const {
    return forms_dictionary_word(board, dictionary);
}

bool word_tictactoe_board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    unsigned char uch = static_cast<unsigned char>(move.get_symbol());

    if (x < 0 || x >= 3 || y < 0 || y >= 3) return false;
    if (board[x][y] != blank_symbol) return false;
    if (!std::isalpha(uch)) return false;

    board[x][y] = static_cast<char>(std::toupper(uch));
    n_moves++;
    return true;
}

bool word_tictactoe_board::is_win(const bgf::Player<char>&) const {
    return has_valid_word();
}

bool word_tictactoe_board::is_draw(const bgf::Player<char>& player) const {
    return (n_moves >= MaxMoves) && !is_win(player);
}

std::vector<bgf::Move<char>> word_tictactoe_board::get_valid_moves(char) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == blank_symbol) {
                for (char ch = 'A'; ch <= 'Z'; ++ch) {
                    moves.emplace_back(r, c, ch);
                }
            }
        }
    }
    return moves;
}

word_ai_player::word_ai_player(const std::string& name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

std::optional<bgf::Move<char>> word_ai_player::choose_move() {
    const auto* wb = dynamic_cast<const word_tictactoe_board*>(get_board_ptr());
    if (!wb) return std::nullopt;

    const auto& grid = wb->get_board_matrix();
    const auto& dict = wb->get_dictionary();


    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (grid[r][c] == ' ') {
                for (char ch = 'A'; ch <= 'Z'; ++ch) {
                    auto copy = grid;
                    copy[r][c] = ch;
                    if (forms_dictionary_word(copy, dict)) {
                        return bgf::Move<char>(r, c, ch);
                    }
                }
            }
        }
    }


    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (grid[r][c] == ' ') {
                for (const std::string& w : dict) {
                    if (w.size() == 3) {
                        return bgf::Move<char>(r, c, w[0]);
                    }
                }
                return bgf::Move<char>(r, c, 'A');
            }
        }
    }

    return std::nullopt;
}

word_tictactoe_UI::word_tictactoe_UI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> word_tictactoe_UI::setup_players() {
    std::string name1 = prompt_player_name("Player 1");
    bgf::PlayerType type1 = prompt_player_type("Player 1");

    std::string name2 = prompt_player_name("Player 2");
    bgf::PlayerType type2 = prompt_player_type("Player 2");

    auto make_player = [](const std::string& name, char sym, bgf::PlayerType type) -> std::shared_ptr<bgf::Player<char>> {
        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        }
        if (type == bgf::PlayerType::AI) {
            return std::make_shared<word_ai_player>(name, sym);
        }
        return std::make_shared<bgf::Player<char>>(name, sym, type);
    };

    auto p1 = make_player(name1, '1', type1);
    auto p2 = make_player(name2, '2', type2);

    return {p1, p2};
}

std::optional<bgf::Move<char>> word_tictactoe_UI::get_human_move(const bgf::Player<char>& player) {
    int row = 0, col = 0;
    char letter = ' ';

    while (true) {
        std::cout << player.get_name() << " enter row (0..2), col (0..2), and letter (A..Z): ";

        if (std::cin >> row >> col >> letter) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            unsigned char uch = static_cast<unsigned char>(letter);
            if (std::isalpha(uch)) {
                return bgf::Move<char>(row, col, static_cast<char>(std::toupper(uch)));
            }
            std::cout << "Invalid letter. Please enter an English letter (A..Z).\n";
            continue;
        }

        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two integers and one letter.\n";
    }
}

void play_word_tic_tac_toe() {
    auto ui = std::make_shared<word_tictactoe_UI>();
    auto board = std::make_shared<word_tictactoe_board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}