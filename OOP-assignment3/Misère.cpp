
#include "Misère.h"
#include <algorithm>
#include <iostream>
#include <limits>



MisereBoard::MisereBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool MisereBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool MisereBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}
namespace {
bool line3(const std::vector<std::vector<char>>& m, char s) {
    for (int i = 0; i < 3; ++i)
        if ((m[i][0] == s && m[i][1] == s && m[i][2] == s) || (m[0][i] == s && m[1][i] == s && m[2][i] == s)) return true;
    return (m[0][0] == s && m[1][1] == s && m[2][2] == s) || (m[0][2] == s && m[1][1] == s && m[2][0] == s);
}
}

MisereSmartAI::MisereSmartAI(std::string name, char symbol, int depth)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI), max_depth(depth) {}

int MisereSmartAI::minimax(bgf::Board<char>& b, int d, bool max_p, int a, int b_val) {
    const auto& m = b.get_board_matrix();
    char opp = (symbol == 'X' ? 'O' : 'X');
    if (line3(m, symbol)) return -100 - d;
    if (line3(m, opp)) return 100 + d;
    if (b.get_n_moves() >= 9 || d == 0) return 0;

    int best = max_p ? -1000 : 1000;
    for (int r = 0; r < 3; ++r) for (int c = 0; c < 3; ++c) {
        if (m[r][c] != ' ') continue;
        bgf::Move<char> mv(r, c, max_p ? symbol : opp);
        b.update_board(mv);
        int v = minimax(b, d - 1, !max_p, a, b_val);
        b.undo_move(mv);
        if (max_p) { best = std::max(best, v); a = std::max(a, best); }
        else { best = std::min(best, v); b_val = std::min(b_val, best); }
        if (b_val <= a) return best;
    }
    return best;
}

std::optional<bgf::Move<char>> MisereSmartAI::choose_move() {
    auto* cur = const_cast<bgf::Board<char>*>(get_board_ptr());
    if (!cur) return std::nullopt;
    const auto& m = cur->get_board_matrix();
    int best = -1000;
    std::optional<bgf::Move<char>> res;
    for (int r = 0; r < 3; ++r) for (int c = 0; c < 3; ++c) {
        if (m[r][c] != ' ') continue;
        bgf::Move<char> mv(r, c, symbol);
        cur->update_board(mv);
        int v = minimax(*cur, max_depth - 1, false, -1000, 1000);
        cur->undo_move(mv);
        if (v > best) { best = v; res = mv; }
    }
    return res;
}
bool MisereBoard::is_win(const bgf::Player<char>&) const {
    return false;
}
bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s) || 
            (board[0][0] == s && board[1][1] == s && board[2][2] == s)||
            (board[0][2] == s && board[1][1] == s && board[2][0] == s)) {
            return true;
        }
    }
return false;

}

bool MisereBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_lose(player);
}
std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

MisereConsoleUI::MisereConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereConsoleUI::setup_players() {
    auto mk = [](const std::string& lbl, char s) -> std::shared_ptr<bgf::Player<char>> {
        std::string n; int t = 1;
        std::cout << "Enter " << lbl << " (" << s << ") name: "; std::cin >> n;
        std::cout << "Type (1: Human, 2: Random, 3: Smart AI): ";
        while (!(std::cin >> t) || t < 1 || t > 3) { std::cin.clear(); std::cin.ignore(10000, '\n'); }
        if (t == 3) return std::make_shared<MisereSmartAI>(n, s);
        if (t == 2) return std::make_shared<bgf::RandomPlayer<char>>(n, s);
        return std::make_shared<bgf::Player<char>>(n, s, bgf::PlayerType::HUMAN);
    };
    return {mk("Player 1", 'X'), mk("Player 2", 'O')};
}
std::optional<bgf::Move<char>> MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
};
void run_misere_game() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
};