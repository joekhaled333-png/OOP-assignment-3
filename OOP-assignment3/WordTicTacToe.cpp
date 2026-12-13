#include "WordTicTacToe.h"
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

word_tictactoe_board::word_tictactoe_board() : bgf::Board<char>(3, 3, blank_symbol) {
    if (!load_dictionary("dic.txt")) {
        std::cerr << "Failed to load dictionary." << std::endl;
    }
}
bool word_tictactoe_board::load_dictionary(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return false;
    }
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
            if (all_alpha) {
                dictionary.insert(word);
            }
        }
    }
    return !dictionary.empty();
}
bool word_tictactoe_board :: has_valid_word() const {
    auto check_word = [&](char a , char b, char c)-> bool{
        if (a == blank_symbol || b == blank_symbol || c == blank_symbol) {
            return false;
        }
        std::string w = {a, b, c};
        return dictionary.find(w) != dictionary.end();
    };
    for (int i = 0; i<3 ; i++){
        if (check_word(board[i][0], board[i][1], board[i][2])) {
            return true;
        }
        if (check_word(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
        }
        if (check_word(board[0][0], board[1][1], board[2][2])) {
            return true;
        }
        if (check_word(board[0][2], board[1][1], board[2][0])) {
            return true;
        }
        return false;
}
bool word_tictactoe_board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    unsigned char uch = static_cast<unsigned char>(move.get_symbol());
    if (x < 0 || x >= 3 || y < 0 || y >= 3) {
        return false;
    }
    if (board[x][y] != blank_symbol) {
        return false;
    }
    if (!std::isalpha(uch)) {
        return false;
    }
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
word_tictactoe_UI::word_tictactoe_UI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> word_tictactoe_UI::setup_players() {
    std::string name1 = prompt_player_name("Player 1");
    bgf::PlayerType type1 = prompt_player_type("Player 1");

    std::string name2 = prompt_player_name("Player 2");
    bgf::PlayerType type2 = prompt_player_type("Player 2");

    auto p1 = std::make_shared<bgf::Player<char>>(name1, '1', type1);
    auto p2 = std::make_shared<bgf::Player<char>>(name2, '2', type2);

    return {p1, p2};
}

std::optional<bgf::Move<char>> word_tictactoe_UI::get_human_move(const bgf::Player<char>& player) {
    int row = 0, col = 0;
    char letter = ' ';

    while (true) {
        std::cout << player.get_name() << " enter row (0..2), col (0..2), and letter (A..Z): ";

        if (std::cin >> row >> col >> letter) {
            return bgf::Move<char>(row, col, letter);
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