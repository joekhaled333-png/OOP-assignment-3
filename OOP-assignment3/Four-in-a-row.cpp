#include <cstdlib>
#include <algorithm>
#include "Four-in-a-row.h"


static int a=0;
static int b=0;

Four_in_a_row_board::Four_in_a_row_board(): bgf::Board<char>(6, 7, BLANK) {}

bool Four_in_a_row_board::update_board(const bgf::Move<char>& move) {
    int y = move.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(0, y) || board[0][y] != BLANK ) {
        return false;
    }
    for (int i = rows-1; i >=0 ; --i) {

        if ( board[i][y] == BLANK  ){
            board[i][y] = sym;
            a =i;
            b=y;
            ++n_moves;
            return true;}

    }
return false;
}

bool Four_in_a_row_board::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    int n=0;
    if (a<=2){if (board[a+1][b]==s && board[a][b]==s && board[a+2][b]==s && board[a+3][b]==s){return true;}}
    for (int i = b-1; i >=0 ; --i) {
        if (board[a][i] == s && board[a][b] == s) { n++; }
        else break;
        if (n == 3) {return true;}
    }
    for (int i = b+1; i < columns; ++i) {
        if (board[a][i] == s && board[a][b] == s) { n++;}
        else break;
        if (n == 3) {return true;}
    }
    n=0;
    for (int i = a+1,j = b+1; i < rows && j < columns ; ++j, ++i) {
        if (board[i][j]==s && board[a][b]==s){n++;}
        else break;
        if (n==3){ return true;}

    }
    for (int i = a-1,j = b-1; i >=0 && j >=0 ; --j, --i) {
        if (board[i][j]==s && board[a][b]==s){n++;}
        else break;
        if (n==3){ return true;}
    }
    n=0;
    for (int i = a+1,j = b-1; i < rows && j >=0 ; --j, ++i) {
        if (board[i][j]==s && board[a][b]==s){n++;}
        else break;
        if (n==3){ return true;}

    }
    for (int i = a-1,j = b+1; i >=0 && j < columns ; ++j, --i) {
        if (board[i][j]==s && board[a][b]==s){n++;}
        else break;
        if (n==3){ return true;}
    }
    return false;
}

bool Four_in_a_row_board::is_draw(const bgf::Player<char>& player) const
{
    return n_moves == 42 && !is_win(player);
}

std::vector<bgf::Move<char>> Four_in_a_row_board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int j = 0; j < columns; ++j) {
        if (board[0][j] == BLANK) {
            moves.emplace_back(0, j, symbol);
        }
    }

    return moves;
}

bool Four_in_a_row_board::undo_move(const bgf::Move<char>& move) {
    int y = move.get_y();
    if (!in_bounds(0, y)) return false;
    for (int i = 0; i < rows; ++i) {            // top piece of the column
        if (board[i][y] != BLANK) { board[i][y] = BLANK; --n_moves; return true; }
    }
    return false;
}

std::unique_ptr<bgf::Board<char>> Four_in_a_row_board::clone() const {
    return std::make_unique<Four_in_a_row_board>(*this);
}

Four_in_a_row_AIPlayer::Four_in_a_row_AIPlayer(std::string name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI),
          opp_symbol(symbol == 'X' ? 'O' : 'X'),
          me_probe(name, symbol, bgf::PlayerType::AI),
          opp_probe("Opponent", opp_symbol, bgf::PlayerType::HUMAN) {}


static void center_first(std::vector<bgf::Move<char>>& moves) {
    std::stable_sort(moves.begin(), moves.end(), [](const bgf::Move<char>& x, const bgf::Move<char>& y) {
        return std::abs(x.get_y() - 3) < std::abs(y.get_y() - 3);
    });
}

int Four_in_a_row_AIPlayer::search(bgf::Board<char>& b, int depth, int alpha, int beta, bool maximizing) const
{
    std::vector<bgf::Move<char>> moves = b.get_valid_moves(maximizing ? symbol : opp_symbol);
    if (moves.empty() || depth == 0) return 0;
    center_first(moves);
    const bgf::Player<char>& mover = maximizing ? me_probe : opp_probe;

    int best = maximizing ? -1000000 : 1000000;
    for (const auto& m : moves) {
        b.update_board(m);
        int score;
        if (b.is_win(mover)) score = maximizing ? 100 + depth : -100 - depth;
        else score = search(b, depth - 1, alpha, beta, !maximizing);
        b.undo_move(m);

        if (maximizing) { best = std::max(best, score); alpha = std::max(alpha, best); }
        else            { best = std::min(best, score); beta  = std::min(beta, best); }
        if (alpha >= beta) break;
    }
    return best;
}

std::optional<bgf::Move<char>> Four_in_a_row_AIPlayer::choose_move() {
    const bgf::Board<char>* real = get_board_ptr();
    if (!real) return std::nullopt;
    std::unique_ptr<bgf::Board<char>> sim = real->clone();
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;
    center_first(moves);

    const int DEPTH = 6;
    std::optional<bgf::Move<char>> best_move = moves[0];
    int best_score = -1000000;
    for (const auto& m : moves) {
        sim->update_board(m);
        int score = sim->is_win(me_probe) ? 100 + DEPTH : search(*sim, DEPTH - 1, best_score, 1000000, false);
        sim->undo_move(m);
        if (score > best_score) { best_score = score; best_move = m; }
    }
    return best_move;
}

Four_in_a_row_ConsoleUI::Four_in_a_row_ConsoleUI(): bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> Four_in_a_row_ConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return std::make_shared<Four_in_a_row_AIPlayer>(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
            create_player("Player X", 'X'),
            create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>>
Four_in_a_row_ConsoleUI::get_human_move(const bgf::Player<char>& player)
{
    int column;

    while (true)
    {
        std::cout << "\nPlayer " << player.get_name()
                  << " (" << player.get_symbol() << ")\n";

        std::cout << "Enter column (0-6): ";

        if (!(std::cin >> column))
        {
            if (std::cin.eof())
                return std::nullopt;

            std::cin.clear();
            std::cin.ignore(
                    std::numeric_limits<std::streamsize>::max(), '\n'
            );

            std::cout << "Invalid input. Enter a number.\n";
            continue;
        }

        const bgf::Board<char>* current_board = player.get_board_ptr();

        if (column < 0 || column >= current_board->get_columns())
        {
            std::cout << "Invalid column. Choose from 0 to 6.\n";
            continue;
        }

        if (current_board->get_cell(0, column) != ' ')
        {
            std::cout << "This column is full. Choose another one.\n";
            continue;
        }

        return bgf::Move<char>(0, column, player.get_symbol());
    }
}
void play_four_in_a_row() {
    auto ui = std::make_shared<Four_in_a_row_ConsoleUI>();
    auto board = std::make_shared<Four_in_a_row_board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}


