#include "SUS.h"
#include <algorithm>



SUS_board::SUS_board(): bgf::Board<char>(3, 3, BLANK) {}

bool SUS_board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();


    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    history.emplace_back(scoreS, scoreU);
    if (sym == 'S') {

        // Horizontal
        if (y == 0) {
            if (board[x][y+1] == 'U' && board[x][y+2] == 'S')
                scoreS++;
        }
        else if (y == 2) {
            if (board[x][y-1] == 'U' && board[x][y-2] == 'S')
                scoreS++;
        }

        // Vertical
        if (x == 0) {
            if (board[x+1][y] == 'U' && board[x+2][y] == 'S')
                scoreS++;
        }
        else if (x == 2) {
            if (board[x-1][y] == 'U' && board[x-2][y] == 'S')
                scoreS++;
        }

        // Diagonals
        if (x == 0 && y == 0) {
            if (board[1][1] == 'U' && board[2][2] == 'S')
                scoreS++;
        }

        if (x == 0 && y == 2) {
            if (board[1][1] == 'U' && board[2][0] == 'S')
                scoreS++;
        }

        if (x == 2 && y == 0) {
            if (board[1][1] == 'U' && board[0][2] == 'S')
                scoreS++;
        }

        if (x == 2 && y == 2) {
            if (board[1][1] == 'U' && board[0][0] == 'S')
                scoreS++;
        }
    }

    else if (sym == 'U') {

        // Horizontal
        if (y == 1) {
            if (board[x][0] == 'S' && board[x][2] == 'S')
                scoreU++;
        }

        // Vertical
        if (x == 1) {
            if (board[0][y] == 'S' && board[2][y] == 'S')
                scoreU++;
        }

        // Diagonals
        if (x == 1 && y == 1) {

            if (board[0][0] == 'S' && board[2][2] == 'S')
                scoreU++;

            if (board[0][2] == 'S' && board[2][0] == 'S')
                scoreU++;
        }
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool SUS_board::is_win(const bgf::Player<char>& player) const
{
    if (n_moves != 9)
        return false;

    if (player.get_symbol() == 'S')
        return scoreS > scoreU;

    return scoreU > scoreS;
}

bool SUS_board::is_draw(const bgf::Player<char>& player) const
{
    return n_moves == 9 && scoreS == scoreU;
}

std::vector<bgf::Move<char>> SUS_board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}


bool SUS_board::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK || history.empty()) return false;

    board[x][y] = BLANK;
    --n_moves;
    scoreS = history.back().first;
    scoreU = history.back().second;
    history.pop_back();
    return true;
}

std::unique_ptr<bgf::Board<char>> SUS_board::clone() const {
    return std::make_unique<SUS_board>(*this);
}

int SUS_board::get_score(char symbol) const {
    return symbol == 'S' ? scoreS : scoreU;
}


SUS_AIPlayer::SUS_AIPlayer(std::string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI),
          opp_symbol(symbol == 'S' ? 'U' : 'S') {}


int SUS_AIPlayer::search(SUS_board& b, int alpha, int beta, bool maximizing) const {
    std::vector<bgf::Move<char>> moves = b.get_valid_moves(maximizing ? symbol : opp_symbol);
    if (moves.empty())
        return b.get_score(symbol) - b.get_score(opp_symbol);

    int best = maximizing ? -1000 : 1000;
    for (const auto& m : moves) {
        b.update_board(m);
        int score = search(b, alpha, beta, !maximizing);
        b.undo_move(m);

        if (maximizing) { best = std::max(best, score); alpha = std::max(alpha, best); }
        else            { best = std::min(best, score); beta  = std::min(beta, best); }
        if (alpha >= beta) break;
    }
    return best;
}

std::optional<bgf::Move<char>> SUS_AIPlayer::choose_move() {
    const bgf::Board<char>* real = get_board_ptr();
    if (!real) return std::nullopt;
    std::unique_ptr<bgf::Board<char>> copy = real->clone();
    if (!copy) return std::nullopt;
    SUS_board* sim = dynamic_cast<SUS_board*>(copy.get());
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    std::optional<bgf::Move<char>> best_move = moves[0];
    int best_score = -1000;
    for (const auto& m : moves) {
        sim->update_board(m);
        int score = search(*sim, best_score, 1000, false);
        sim->undo_move(m);
        if (score > best_score) { best_score = score; best_move = m; }
    }
    return best_move;
}

SUS_ConsoleUI::SUS_ConsoleUI(): bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUS_ConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return std::make_shared<SUS_AIPlayer>(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
            create_player("Player S", 'S'),
            create_player("Player U", 'U')
    };
}

std::optional<bgf::Move<char>> SUS_ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}


void play_SUS() {
    auto ui = std::make_shared<SUS_ConsoleUI>();
    auto board = std::make_shared<SUS_board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}