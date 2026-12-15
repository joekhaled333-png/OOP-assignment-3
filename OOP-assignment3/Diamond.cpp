#include "Diamond.h"
#include <cmath>
#include <algorithm>
#include <limits>
#include <tuple>
bool Diamond_board::is_inside(int r, int c) const {
    if (r < 0 || r >= size || c < 0 || c >= size) {
        return false;
    }
    if (std::abs(r - 2) + std::abs(c - 2) <= 2) {
        return true;
    }
    return false;
};
Diamond_board::Diamond_board() : Board<char>(5, 5, '.') {
    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            if (is_inside(r, c)) {
                board[r][c] = empty_cell;}
           else{
                board[r][c] = outside_cell;
            }
        }
    }
};
bool Diamond_board::update_board(const bgf::Move<char>& move) {
    int r = move.get_x();
    int c = move.get_y();
    char s = move.get_symbol();

    if (!is_inside(r, c)) {
        return false;
    }
    if (board[r][c] != empty_cell) {
        return false;
    }

    board[r][c] = s;
    n_moves++;
    return true;
};

namespace {
struct Line { std::vector<std::pair<int, int>> c; int len; };
bool in_d(int r, int c) { return r >= 0 && r < 5 && c >= 0 && c < 5 && std::abs(r - 2) + std::abs(c - 2) <= 2; }

const auto& all_lines() {
    static const auto lines = []() {
        std::vector<Line> v;
        const std::pair<int, int> dirs[] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
        for (int len : {3, 4}) {
            for (auto [dr, dc] : dirs) {
                for (int r = 0; r < 5; ++r) for (int c = 0; c < 5; ++c) {
                    std::vector<std::pair<int, int>> pts;
                    for (int k = 0; k < len; ++k) {
                        int nr = r + dr * k, nc = c + dc * k;
                        if (!in_d(nr, nc)) { pts.clear(); break; }
                        pts.push_back({nr, nc});
                    }
                    if ((int)pts.size() == len) v.push_back({pts, len});
                }
            }
        }
        return v;
    }();
    return lines;
}

bool has_line(const std::vector<std::vector<char>>& m, char s, int len) {
    for (const auto& l : all_lines()) {
        if (l.len != len) continue;
        bool ok = true;
        for (auto [r, c] : l.c) if (m[r][c] != s) { ok = false; break; }
        if (ok) return true;
    }
    return false;
}

int eval_sym(const std::vector<std::vector<char>>& m, char s, char opp) {
    if (has_line(m, s, 3) && has_line(m, s, 4)) return 100000;
    int sc = (has_line(m, s, 3) ? 2500 : 0) + (has_line(m, s, 4) ? 3500 : 0) + (m[2][2] == s ? 40 : 0);
    for (const auto& l : all_lines()) {
        int own = 0, blocked = 0;
        for (auto [r, c] : l.c) { own += (m[r][c] == s); blocked += (m[r][c] == opp); }
        if (blocked) continue;
        if (own == l.len - 1) sc += (l.len == 4 ? 220 : 140);
        else if (own == l.len - 2 && own > 0) sc += 35;
    }
    return sc;
}
};
bool Diamond_board::undo_move(const bgf::Move<char>& move) {
    int r = move.get_x(), c = move.get_y();
    if (!is_inside(r, c) || board[r][c] == empty_cell || board[r][c] == outside_cell) return false;
    board[r][c] = empty_cell;
    if (n_moves > 0) --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> Diamond_board::clone() const { return std::make_unique<Diamond_board>(*this); }

std::vector<bgf::Move<char>> Diamond_board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < size; ++r) for (int c = 0; c < size; ++c)
        if (is_inside(r, c) && board[r][c] == empty_cell) moves.emplace_back(r, c, symbol);
    return moves;
}
bool Diamond_board::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    struct FoundLine {
        int len;
        int dir;
    };

    std::vector<FoundLine> lines;

    for (int r = 0; r < size; ++r) {
        for (int c = 0; c <= size - 3; ++c) {
            if (is_inside(r, c) && is_inside(r, c + 1) && is_inside(r, c + 2) &&
                board[r][c] == s && board[r][c + 1] == s && board[r][c + 2] == s) {
                lines.push_back({3, 0});
            }
        }
        for (int c = 0; c <= size - 4; ++c) {
            if (is_inside(r, c) && is_inside(r, c + 1) && is_inside(r, c + 2) && is_inside(r, c + 3) &&
                board[r][c] == s && board[r][c + 1] == s && board[r][c + 2] == s && board[r][c + 3] == s) {
                lines.push_back({4, 0});
            }
        }
    }

    for (int c = 0; c < size; ++c) {
        for (int r = 0; r <= size - 3; ++r) {
            if (is_inside(r, c) && is_inside(r + 1, c) && is_inside(r + 2, c) &&
                board[r][c] == s && board[r + 1][c] == s && board[r + 2][c] == s) {
                lines.push_back({3, 1});
            }
        }
        for (int r = 0; r <= size - 4; ++r) {
            if (is_inside(r, c) && is_inside(r + 1, c) && is_inside(r + 2, c) && is_inside(r + 3, c) &&
                board[r][c] == s && board[r + 1][c] == s && board[r + 2][c] == s && board[r + 3][c] == s) {
                lines.push_back({4, 1});
            }
        }
    }

    for (int r = 0; r <= size - 3; ++r) {
        for (int c = 0; c <= size - 3; ++c) {
            if (is_inside(r, c) && is_inside(r + 1, c + 1) && is_inside(r + 2, c + 2) &&
                board[r][c] == s && board[r + 1][c + 1] == s && board[r + 2][c + 2] == s) {
                lines.push_back({3, 2});
            }
        }
    }
    for (int r = 0; r <= size - 4; ++r) {
        for (int c = 0; c <= size - 4; ++c) {
            if (is_inside(r, c) && is_inside(r + 1, c + 1) && is_inside(r + 2, c + 2) && is_inside(r + 3, c + 3) &&
                board[r][c] == s && board[r + 1][c + 1] == s && board[r + 2][c + 2] == s && board[r + 3][c + 3] == s) {
                lines.push_back({4, 2});
            }
        }
    }

    for (int r = 0; r <= size - 3; ++r) {
        for (int c = 2; c < size; ++c) {
            if (is_inside(r, c) && is_inside(r + 1, c - 1) && is_inside(r + 2, c - 2) &&
                board[r][c] == s && board[r + 1][c - 1] == s && board[r + 2][c - 2] == s) {
                lines.push_back({3, 3});
            }
        }
    }
    for (int r = 0; r <= size - 4; ++r) {
        for (int c = 3; c < size; ++c) {
            if (is_inside(r, c) && is_inside(r + 1, c - 1) && is_inside(r + 2, c - 2) && is_inside(r + 3, c - 3) &&
                board[r][c] == s && board[r + 1][c - 1] == s && board[r + 2][c - 2] == s && board[r + 3][c - 3] == s) {
                lines.push_back({4, 3});
            }
        }
    }

    for (const auto& l3 : lines) {
        if (l3.len != 3) continue;
        for (const auto& l4 : lines) {
            if (l4.len != 4) continue;
            if (l3.dir != l4.dir) {
                return true;
            }
        }
    }

    return false;
}
 bool Diamond_board:: is_draw(const bgf::Player<char>& player) const{
    if (n_moves == 13 && !is_win(player)) {
        return true;
    }
    return false;
};   
bool Diamond_board::game_is_over(const bgf::Player<char>& player) const {
    return is_win(player) || is_draw(player);
};
Diamond_Smart_AI::Diamond_Smart_AI(std::string name, char symbol, int depth)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI), max_depth(depth) {}

char Diamond_Smart_AI::opponent_symbol() const { return symbol == 'X' ? 'O' : 'X'; }

int Diamond_Smart_AI::evaluate_board(const bgf::Board<char>& b) const {
    const auto& m = b.get_board_matrix();
    int a = eval_sym(m, symbol, opponent_symbol()), o = eval_sym(m, opponent_symbol(), symbol);
    return a >= 100000 ? 100000 : (o >= 100000 ? -100000 : a - o);
}

int Diamond_Smart_AI::minimax(bgf::Board<char>& b, int depth, bool max_turn, int alpha, int beta) {
    bgf::Player<char> ai_p("AI", symbol, bgf::PlayerType::AI), opp_p("OPP", opponent_symbol(), bgf::PlayerType::HUMAN);
    if (b.is_win(ai_p)) return 100000 + depth * 100;
    if (b.is_win(opp_p)) return -100000 - depth * 100;
    if (b.get_n_moves() >= 13 || depth == 0) return evaluate_board(b);

    auto moves = b.get_valid_moves(max_turn ? symbol : opponent_symbol());
    if (moves.empty()) return evaluate_board(b);

    int best = max_turn ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    for (const auto& mv : moves) {
        if (!b.update_board(mv)) continue;
        int val = minimax(b, depth - 1, !max_turn, alpha, beta);
        b.undo_move(mv);
        if (max_turn) { best = std::max(best, val); alpha = std::max(alpha, best); }
        else { best = std::min(best, val); beta = std::min(beta, best); }
        if (beta <= alpha) break;
    }
    return best;
}

std::optional<bgf::Move<char>> Diamond_Smart_AI::choose_move() {
    const auto* cur = get_board_ptr();
    if (!cur) return std::nullopt;
    auto moves = cur->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;
    if (cur->get_n_moves() == 0) return bgf::Move<char>(2, 2, symbol);

    auto sim = cur->clone();
    if (!sim) return moves.front();

    int best_sc = std::numeric_limits<int>::min();
    bgf::Move<char> best_mv = moves.front();
    for (const auto& mv : moves) {
        if (!sim->update_board(mv)) continue;
        int sc = minimax(*sim, max_depth - 1, false, std::numeric_limits<int>::min(), std::numeric_limits<int>::max());
        sim->undo_move(mv);
        if (sc > best_sc) { best_sc = sc; best_mv = mv; }
    }
    return best_mv;
}
Diamond_UI::Diamond_UI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> Diamond_UI::setup_players() {
    auto make_p = [](const std::string& lbl, char sym) -> std::shared_ptr<bgf::Player<char>> {
        std::string name;
        int type_choice = 1;

        std::cout << "Enter " << lbl << " (" << sym << ") name: ";
        std::cin >> name;

        std::cout << "Choose " << lbl << " type (1: Human, 2: Random, 3: Smart AI): ";
        while (!(std::cin >> type_choice) || type_choice < 1 || type_choice > 3) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Enter 1, 2, or 3: ";
        }

        if (type_choice == 3) return std::make_shared<Diamond_Smart_AI>(name, sym, 5);
        if (type_choice == 2) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
    };

    return {make_p("Player 1", 'X'), make_p("Player 2", 'O')};
};
std::optional<bgf::Move<char>> Diamond_UI::get_human_move(const bgf::Player<char>& player) {
    static bool shown = false;
    int row = 0, col = 0;

    while (true) {
        std::cout << player.get_name()
                  << " (" << player.get_symbol()
                  << ") enter row and col: ";

        if (std::cin >> row >> col) {
            return bgf::Move<char>(row, col, player.get_symbol());
        }

        if (std::cin.eof()) {
            return std::nullopt;
        }

        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        if (!shown) {
            std::cout << "Invalid input. Please enter two integers.\n";
            shown = true;
        }
    }
} ;
void run_diamond_game() {
    auto ui = std::make_shared<Diamond_UI>();
    auto board = std::make_shared<Diamond_board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}




