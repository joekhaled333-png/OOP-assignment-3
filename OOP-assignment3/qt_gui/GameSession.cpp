// GameSession.cpp
// Wraps every existing game (unchanged) behind the GameSession interface.
// Nothing in the framework or in the game files is modified: we only use their
// public classes (Board, Player, GameEngine) exactly as XO-Windows.cpp does.

#include "GameSession.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <random>
#include <type_traits>
#include <unordered_set>

#include "BoardGame_Framework.h"

#include "5x5_Tic_Tac_Toe.h"
#include "Diamond.h"
#include "Four-in-a-row.h"
#include "FourByFour_Game.h"
#include "Memory_Game.h"
#include "Misere.h"
#include "Numerical.h"
#include "Pyramid_Game.h"
#include "SUS.h"
#include "Ultimate_Game.h"
#include "WordTicTacToe.h"

namespace gui {
namespace {

using Matrix = std::vector<std::vector<CellView>>;

template <typename T>
std::string defaultText(T v) {
    if constexpr (std::is_same_v<T, char>) {
        return std::string(1, v);
    } else {
        return std::to_string(v);
    }
}

// ---------------------------------------------------------------------------
// Everything that differs from one game to another lives in a GameDef.
// ---------------------------------------------------------------------------
template <typename T>
struct GameDef {
    GameInfo info;
    T sym[2];                 // symbols of player 1 and player 2
    T blank;                  // empty cell
    bool hasHidden = false;   // Memory game
    T hidden{};

    std::function<std::shared_ptr<bgf::Board<T>>()> makeBoard;
    std::function<bool(int, int)> playable;   // empty = every cell is playable
    std::function<int(T)> owner;              // which player a symbol belongs to
    bool revealOnFinish = false;

    // Computer players
    bool randomWorks = false;  // board implements get_valid_moves()
    std::function<std::shared_ptr<bgf::Player<T>>(const std::string&, T)> smart;  // the game's own AI
    std::function<std::vector<bgf::Move<T>>(const bgf::Board<T>&, T)> candidates;
    std::function<std::shared_ptr<bgf::Board<T>>(const bgf::Board<T>&)> copyBoard;
    std::function<int(const std::vector<std::vector<T>>&, T)> evaluate;
    bool defend = false;       // smart fallback also avoids leaving an immediate win

    // Extras
    std::function<std::string(const bgf::Board<T>&)> score;
    std::function<std::vector<PickOption>(const bgf::Board<T>&)> pickOptions;
    std::function<void(Matrix&)> decorate;   // winning-line highlight (when the game ends)

    // Safety net for a game whose board is full but whose engine status never leaves
    // IN_PROGRESS (see SUS). Returns InProgress when there is nothing to override.
    std::function<Outcome(const bgf::Board<T>&)> forcedOutcome;
};

// ---------------------------------------------------------------------------
// Fallback computer: used when a game has no get_valid_moves() / no Smart AI.
//   random mode: any legal move
//   smart  mode: take a win, avoid a loss, avoid leaving an immediate win
// It only uses the public Board interface, so it works with any game.
// ---------------------------------------------------------------------------
template <typename T>
class GuiComputer : public bgf::Player<T> {
public:
    GuiComputer(std::string name, T symbol, const GameDef<T>* def, bool smart)
        : bgf::Player<T>(std::move(name), symbol,
                         smart ? bgf::PlayerType::AI : bgf::PlayerType::RANDOM),
          def_(def), smart_(smart) {}

    std::optional<bgf::Move<T>> choose_move() override {
        const bgf::Board<T>* b = this->get_board_ptr();
        if (!b) return std::nullopt;

        auto cands = def_->candidates ? def_->candidates(*b, this->symbol)
                                      : b->get_valid_moves(this->symbol);

        struct Scored {
            bgf::Move<T> move;
            int score;
        };
        std::vector<Scored> legal;
        legal.reserve(cands.size());

        for (const auto& m : cands) {
            auto copy = copyOf(*b);
            if (!copy || !copy->update_board(m)) continue;  // illegal move, skip it
            int s = 0;
            if (smart_) {
                if (copy->is_win(*this)) s += 100000;
                if (copy->is_lose(*this)) s -= 100000;
                if (def_->evaluate) s += def_->evaluate(copy->get_board_matrix(), this->symbol);
                if (def_->defend && s < 100000) s -= opponentCanWin(*copy) ? 50000 : 0;
            }
            legal.push_back({m, s});
        }
        if (legal.empty()) return std::nullopt;

        int best = legal.front().score;
        for (const auto& l : legal) best = std::max(best, l.score);
        std::vector<const Scored*> top;
        for (const auto& l : legal)
            if (l.score == best) top.push_back(&l);

        std::uniform_int_distribution<int> dist(0, static_cast<int>(top.size()) - 1);
        return top[dist(rng_)]->move;
    }

private:
    std::shared_ptr<bgf::Board<T>> copyOf(const bgf::Board<T>& b) const {
        if (def_->copyBoard) return def_->copyBoard(b);
        return std::shared_ptr<bgf::Board<T>>(b.clone());
    }

    bool opponentCanWin(const bgf::Board<T>& after) const {
        T oppSym = (this->symbol == def_->sym[0]) ? def_->sym[1] : def_->sym[0];
        bgf::Player<T> opp("opponent", oppSym, bgf::PlayerType::HUMAN);
        auto replies = def_->candidates ? def_->candidates(after, oppSym)
                                        : after.get_valid_moves(oppSym);
        for (const auto& r : replies) {
            auto c = copyOf(after);
            if (c && c->update_board(r) && c->is_win(opp)) return true;
        }
        return false;
    }

    const GameDef<T>* def_;
    bool smart_;
    std::mt19937 rng_{std::random_device{}()};
};

// ---------------------------------------------------------------------------
// Highlight helpers (display only; the rules are still decided by the boards)
// ---------------------------------------------------------------------------
void markRuns(Matrix& cells, int len) {
    const int R = static_cast<int>(cells.size());
    const int C = R ? static_cast<int>(cells[0].size()) : 0;
    const int dr[4] = {0, 1, 1, 1};
    const int dc[4] = {1, 0, 1, -1};
    auto same = [&](int r, int c, const std::string& t) {
        return r >= 0 && r < R && c >= 0 && c < C && cells[r][c].playable && !cells[r][c].hidden &&
               cells[r][c].text == t;
    };
    for (int r = 0; r < R; ++r)
        for (int c = 0; c < C; ++c) {
            const CellView& cv = cells[r][c];
            if (!cv.playable || cv.hidden || cv.text.empty()) continue;
            for (int d = 0; d < 4; ++d) {
                if (same(r - dr[d], c - dc[d], cv.text)) continue;  // not the start of a run
                int n = 0;
                while (same(r + n * dr[d], c + n * dc[d], cv.text)) ++n;
                if (n >= len)
                    for (int k = 0; k < n; ++k) cells[r + k * dr[d]][c + k * dc[d]].highlight = true;
            }
        }
}

void markSumLines(Matrix& cells) {
    auto val = [&](int r, int c) {
        const std::string& t = cells[r][c].text;
        return t.empty() ? 0 : std::atoi(t.c_str());
    };
    auto check = [&](int r0, int c0, int dr, int dc) {
        int sum = 0;
        for (int k = 0; k < 3; ++k) {
            int v = val(r0 + k * dr, c0 + k * dc);
            if (v == 0) return;
            sum += v;
        }
        if (sum == 15)
            for (int k = 0; k < 3; ++k) cells[r0 + k * dr][c0 + k * dc].highlight = true;
    };
    for (int i = 0; i < 3; ++i) {
        check(i, 0, 0, 1);
        check(0, i, 1, 0);
    }
    check(0, 0, 1, 1);
    check(0, 2, 1, -1);
}

const std::unordered_set<std::string>& dictionary() {
    static const std::unordered_set<std::string> words = [] {
        std::unordered_set<std::string> s;
        std::ifstream f("dic.txt");
        std::string w;
        while (f >> w) {
            if (w.size() != 3) continue;
            bool ok = true;
            for (char& ch : w) {
                if (!std::isalpha(static_cast<unsigned char>(ch))) { ok = false; break; }
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            }
            if (ok) s.insert(w);
        }
        return s;
    }();
    return words;
}

void markWords(Matrix& cells) {
    auto word = [&](int r0, int c0, int dr, int dc) {
        std::string w;
        for (int k = 0; k < 3; ++k) {
            const std::string& t = cells[r0 + k * dr][c0 + k * dc].text;
            if (t.empty()) return;
            w += t;
        }
        if (dictionary().count(w))
            for (int k = 0; k < 3; ++k) cells[r0 + k * dr][c0 + k * dc].highlight = true;
    };
    for (int i = 0; i < 3; ++i) {
        word(i, 0, 0, 1);
        word(0, i, 1, 0);
    }
    word(0, 0, 1, 1);
    word(0, 2, 1, -1);
}

int triples(const std::vector<std::vector<char>>& m, char s) {
    const int R = static_cast<int>(m.size());
    const int C = R ? static_cast<int>(m[0].size()) : 0;
    const int dr[4] = {0, 1, 1, 1};
    const int dc[4] = {1, 0, 1, -1};
    int n = 0;
    for (int r = 0; r < R; ++r)
        for (int c = 0; c < C; ++c)
            for (int d = 0; d < 4; ++d) {
                int r2 = r + 2 * dr[d], c2 = c + 2 * dc[d];
                if (r2 < 0 || r2 >= R || c2 < 0 || c2 >= C) continue;
                if (m[r][c] == s && m[r + dr[d]][c + dc[d]] == s && m[r2][c2] == s) ++n;
            }
    return n;
}

template <typename B>
std::function<std::shared_ptr<bgf::Board<char>>()> maker() {
    return [] { return std::make_shared<B>(); };
}

template <typename B>
std::function<std::shared_ptr<bgf::Board<char>>(const bgf::Board<char>&)> copier() {
    return [](const bgf::Board<char>& b) { return std::make_shared<B>(static_cast<const B&>(b)); };
}

int xoOwner(char c) { return c == 'X' ? 1 : (c == 'O' ? 2 : 0); }

// ---------------------------------------------------------------------------
// Session<T>: the generic implementation of GameSession.
// ---------------------------------------------------------------------------
template <typename T>
class Session : public GameSession {
public:
    explicit Session(GameDef<T> d) : def_(std::move(d)) {}

    const GameInfo& info() const override { return def_.info; }

    void start(const PlayerSetup& a, const PlayerSetup& b) override {
        board_ = def_.makeBoard();
        players_[0] = makePlayer(a, 0);
        players_[1] = makePlayer(b, 1);
        engine_ = std::make_unique<bgf::GameEngine<T>>(board_, players_,
                                                       std::shared_ptr<bgf::UI<T>>());
        selected_.reset();
        last_.reset();
        message_.clear();
        pick_ = 0;
        refreshPick();
    }

    std::vector<std::vector<CellView>> view() const override {
        Matrix out;
        if (!engine_) return out;
        const bgf::Board<T>& b = engine_->get_board();
        const bool fin = outcome() != Outcome::InProgress;
        const auto m = (fin && def_.revealOnFinish) ? b.get_board_matrix() : b.get_display_matrix();
        const auto& real = b.get_board_matrix();

        for (size_t r = 0; r < m.size(); ++r) {
            std::vector<CellView> row;
            for (size_t c = 0; c < m[r].size(); ++c) {
                CellView v;
                const T ch = m[r][c];
                v.playable = def_.playable ? def_.playable(static_cast<int>(r), static_cast<int>(c)) : true;
                if (v.playable) {
                    if (def_.hasHidden && ch == def_.hidden) {
                        v.hidden = true;
                        v.text = "?";
                    } else if (ch != def_.blank) {
                        v.text = defaultText(ch);
                        v.owner = def_.owner ? def_.owner(ch) : 0;
                    }
                }
                row.push_back(v);
            }
            out.push_back(row);
        }

        // 4x4: show the selected piece and where it can slide
        if (selected_ && def_.info.input == InputKind::Slide && !fin) {
            const int sr = selected_->first, sc = selected_->second;
            out[sr][sc].selected = true;
            const int dr[4] = {-1, 1, 0, 0}, dc[4] = {0, 0, -1, 1};
            for (int d = 0; d < 4; ++d) {
                int nr = sr + dr[d], nc = sc + dc[d];
                if (nr >= 0 && nr < (int)real.size() && nc >= 0 && nc < (int)real[nr].size() &&
                    real[nr][nc] == def_.blank)
                    out[nr][nc].target = true;
            }
        }

        if (fin && outcome() != Outcome::Draw && def_.decorate) def_.decorate(out);  // only highlight a real win
        return out;
    }

    Outcome outcome() const override {
        if (!engine_) return Outcome::InProgress;
        Outcome o = engineOutcome();
        if (o == Outcome::InProgress && def_.forcedOutcome) o = def_.forcedOutcome(engine_->get_board());
        return o;
    }

    std::string statusText() const override {
        if (!engine_) return "";
        const Outcome o = outcome();
        if (o == Outcome::InProgress) return playerName(currentPlayer()) + "'s turn";
        if (engine_->get_status() != bgf::GameStatus::IN_PROGRESS) return engine_->get_status_message();
        // forced result (engine never finished the game)
        if (o == Outcome::Draw) return "Draw!";
        return playerName(o == Outcome::Player1Wins ? 0 : 1) + " wins!";
    }

    int currentPlayer() const override {
        if (!engine_) return 0;
        return (&engine_->get_current_player() == players_[1].get()) ? 1 : 0;
    }

    std::string playerName(int i) const override { return players_[i] ? players_[i]->get_name() : ""; }

    bool currentIsHuman() const override {
        return engine_ && engine_->get_current_player().get_type() == bgf::PlayerType::HUMAN;
    }

    bool click(int r, int c) override {
        message_.clear();
        if (!engine_ || outcome() != Outcome::InProgress || !currentIsHuman()) return false;
        const T sym = engine_->get_current_player().get_symbol();

        switch (def_.info.input) {
            case InputKind::Column:
                return submit(bgf::Move<T>(0, c, sym));

            case InputKind::Cell: {
                T s = sym;
                if (def_.info.pick != PickKind::None) {
                    if (pick_ == 0) {
                        message_ = def_.info.pick == PickKind::Letter ? "Choose a letter first"
                                                                       : "Choose a number first";
                        return false;
                    }
                    s = static_cast<T>(pick_);
                }
                return submit(bgf::Move<T>(r, c, s));
            }

            case InputKind::Slide: {
                const auto& real = engine_->get_board().get_board_matrix();
                if (real[r][c] == sym) {  // pick (or change) the piece to move
                    selected_ = std::make_pair(r, c);
                    return false;
                }
                if (!selected_) {
                    message_ = "Select one of your pieces first";
                    return false;
                }
                const int cols = static_cast<int>(real[0].size());
                const bool ok = submit(bgf::Move<T>(selected_->first * cols + selected_->second,
                                                    r * cols + c, sym));
                if (ok) selected_.reset();
                else message_ = "That piece can't move there";
                return ok;
            }
        }
        return false;
    }

    bool computerStep() override {
        if (!engine_ || outcome() != Outcome::InProgress || currentIsHuman()) return false;
        const auto before = engine_->get_board().get_board_matrix();
        if (!engine_->step_ai()) {
            message_ = "The computer could not find a move";
            return false;
        }
        last_ = changedCell(before, engine_->get_board().get_board_matrix());
        refreshPick();
        return true;
    }

    std::string message() const override { return message_; }

    std::string hint() const override {
        if (!engine_ || outcome() != Outcome::InProgress) return "";
        if (!currentIsHuman()) return "Computer is thinking...";
        switch (def_.info.input) {
            case InputKind::Column: return "Click a column to drop your disc";
            case InputKind::Slide:
                return selected_ ? "Now click an adjacent empty cell" : "Select one of your pieces";
            case InputKind::Cell: break;
        }
        if (def_.info.pick == PickKind::Letter)
            return pick_ ? std::string("Letter ") + static_cast<char>(pick_) + " selected: click an empty cell"
                         : "Type or pick a letter, then click an empty cell";
        if (def_.info.pick == PickKind::Number)
            return pick_ ? "Number " + std::to_string(pick_) + " selected: click an empty cell"
                         : "Pick a number, then click an empty cell";
        if (def_.info.ultimate)
            return subBoards().activeRow >= 0 ? "Play inside the highlighted board"
                                              : "Play in any open board";
        return "Click an empty cell";
    }

    std::string scoreText() const override {
        return (engine_ && def_.score) ? def_.score(engine_->get_board()) : "";
    }

    std::vector<PickOption> pickOptions() const override {
        return (engine_ && def_.pickOptions) ? def_.pickOptions(engine_->get_board())
                                             : std::vector<PickOption>{};
    }

    int pick() const override { return pick_; }

    void setPick(int v) override {
        if (def_.info.pick == PickKind::Letter) {
            if (std::isalpha(v)) pick_ = std::toupper(v);
        } else if (def_.info.pick == PickKind::Number) {
            for (const auto& o : pickOptions())
                if (o.value == v && o.enabled) pick_ = v;
        }
    }

    std::optional<std::pair<int, int>> lastMove() const override { return last_; }

    SubBoardInfo subBoards() const override {
        SubBoardInfo s;
        if (!def_.info.ultimate || !engine_) return s;
        const auto& m = engine_->get_board().get_board_matrix();
        for (int sr = 0; sr < 3; ++sr)
            for (int sc = 0; sc < 3; ++sc) {
                auto at = [&](int r, int c) { return m[sr * 3 + r][sc * 3 + c]; };
                auto wins = [&](T p) {
                    for (int i = 0; i < 3; ++i) {
                        if (at(i, 0) == p && at(i, 1) == p && at(i, 2) == p) return true;
                        if (at(0, i) == p && at(1, i) == p && at(2, i) == p) return true;
                    }
                    return (at(0, 0) == p && at(1, 1) == p && at(2, 2) == p) ||
                           (at(0, 2) == p && at(1, 1) == p && at(2, 0) == p);
                };
                bool full = true;
                for (int r = 0; r < 3; ++r)
                    for (int c = 0; c < 3; ++c)
                        if (at(r, c) == def_.blank) full = false;
                s.owner[sr][sc] = wins(def_.sym[0]) ? 1 : wins(def_.sym[1]) ? 2 : (full ? 3 : 0);
            }
        if (last_ && outcome() == Outcome::InProgress) {
            const int lr = last_->first % 3, lc = last_->second % 3;
            if (s.owner[lr][lc] == 0) {
                s.activeRow = lr;
                s.activeCol = lc;
            }
        }
        return s;
    }

private:
    Outcome engineOutcome() const {
        switch (engine_->get_status()) {
            case bgf::GameStatus::IN_PROGRESS: return Outcome::InProgress;
            case bgf::GameStatus::WIN: return currentPlayer() == 0 ? Outcome::Player1Wins : Outcome::Player2Wins;
            case bgf::GameStatus::LOSE: return currentPlayer() == 0 ? Outcome::Player2Wins : Outcome::Player1Wins;
            case bgf::GameStatus::DRAW: return Outcome::Draw;
        }
        return Outcome::InProgress;
    }

    std::shared_ptr<bgf::Player<T>> makePlayer(const PlayerSetup& s, int idx) {
        const T sym = def_.sym[idx];
        const std::string name = s.name.empty() ? "Player " + std::to_string(idx + 1) : s.name;
        switch (s.kind) {
            case Kind::Random:
                if (def_.randomWorks) return std::make_shared<bgf::RandomPlayer<T>>(name, sym);
                return std::make_shared<GuiComputer<T>>(name, sym, &def_, false);
            case Kind::Smart:
                if (def_.smart) return def_.smart(name, sym);
                return std::make_shared<GuiComputer<T>>(name, sym, &def_, true);
            case Kind::Human:
            default:
                return std::make_shared<bgf::Player<T>>(name, sym, bgf::PlayerType::HUMAN);
        }
    }

    bool submit(const bgf::Move<T>& mv) {
        const auto before = engine_->get_board().get_board_matrix();
        if (!engine_->submit_move(mv)) {
            message_ = "Invalid move";
            return false;
        }
        last_ = changedCell(before, engine_->get_board().get_board_matrix());
        if (!last_) last_ = std::make_pair(mv.get_x(), mv.get_y());
        refreshPick();
        return true;
    }

    std::optional<std::pair<int, int>> changedCell(const std::vector<std::vector<T>>& before,
                                                   const std::vector<std::vector<T>>& after) const {
        for (size_t r = 0; r < after.size(); ++r)
            for (size_t c = 0; c < after[r].size(); ++c)
                if (before[r][c] != after[r][c] && after[r][c] != def_.blank)
                    return std::make_pair(static_cast<int>(r), static_cast<int>(c));
        return std::nullopt;
    }

    // Numerical: if the selected number is no longer allowed, select the first allowed one.
    void refreshPick() {
        if (def_.info.pick != PickKind::Number) return;
        int first = 0;
        bool valid = false;
        for (const auto& o : pickOptions()) {
            if (!o.enabled) continue;
            if (!first) first = o.value;
            if (o.value == pick_) valid = true;
        }
        if (!valid) pick_ = first;
    }

    GameDef<T> def_;
    std::shared_ptr<bgf::Board<T>> board_;
    std::array<std::shared_ptr<bgf::Player<T>>, 2> players_;
    std::unique_ptr<bgf::GameEngine<T>> engine_;
    std::optional<std::pair<int, int>> selected_;
    std::optional<std::pair<int, int>> last_;
    std::string message_;
    int pick_ = 0;
};

// ---------------------------------------------------------------------------
// The games
// ---------------------------------------------------------------------------
GameDef<char> xoStyle(const std::string& id, const std::string& title, const std::string& tagline,
                      const std::string& accent, const std::string& glyph, int rows, int cols,
                      char blank, const std::string& rules) {
    GameDef<char> d;
    d.info.id = id;
    d.info.title = title;
    d.info.tagline = tagline;
    d.info.accent = accent;
    d.info.glyph = glyph;
    d.info.rules = rules;
    d.info.rows = rows;
    d.info.cols = cols;
    d.info.symbolLabel[0] = "X";
    d.info.symbolLabel[1] = "O";
    d.sym[0] = 'X';
    d.sym[1] = 'O';
    d.blank = blank;
    d.owner = xoOwner;
    return d;
}

std::unique_ptr<GameSession> makeNumerical() {
    GameDef<int> d;
    d.info.id = "numerical";
    d.info.title = "Numerical Tic-Tac-Toe";
    d.info.tagline = "Odd vs even: make 15";
    d.info.rules =
        "Player 1 places odd numbers (1, 3, 5, 7, 9) and Player 2 places even numbers (2, 4, 6, 8). "
        "Each number can be used only once. The first player who completes a row, column or "
        "diagonal that adds up to 15 wins. A full board without a sum of 15 is a draw.";
    d.info.accent = "#F59E0B";
    d.info.glyph = "15";
    d.info.pick = PickKind::Number;
    d.info.symbolLabel[0] = "Odd";
    d.info.symbolLabel[1] = "Even";
    d.sym[0] = 1;
    d.sym[1] = 2;
    d.blank = 0;
    d.makeBoard = [] { return std::make_shared<Numerical_board>(); };
    d.owner = [](int v) { return v % 2 ? 1 : 2; };
    d.pickOptions = [](const bgf::Board<int>& b) {
        bool used[10] = {false};
        for (const auto& row : b.get_board_matrix())
            for (int v : row)
                if (v > 0 && v < 10) used[v] = true;
        const bool oddTurn = b.get_n_moves() % 2 == 0;
        std::vector<PickOption> v;
        for (int n = 1; n <= 9; ++n)
            v.push_back({n, std::to_string(n), !used[n] && ((n % 2 == 1) == oddTurn)});
        return v;
    };
    d.candidates = [pick = d.pickOptions](const bgf::Board<int>& b, int) {
        std::vector<bgf::Move<int>> out;
        const auto& m = b.get_board_matrix();
        for (const auto& o : pick(b)) {
            if (!o.enabled) continue;
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 3; ++c)
                    if (m[r][c] == 0) out.emplace_back(r, c, o.value);
        }
        return out;
    };
    d.copyBoard = [](const bgf::Board<int>& b) {
        return std::make_shared<Numerical_board>(static_cast<const Numerical_board&>(b));
    };
    d.defend = true;
    d.decorate = markSumLines;
    return std::make_unique<Session<int>>(std::move(d));
}

std::unique_ptr<GameSession> makeMemory() {
    auto d = xoStyle("memory", "Memory Tic-Tac-Toe", "Marks are hidden, trust your memory",
                     "#A78BFA", "?", 3, 3, '.',
                     "Classic Tic-Tac-Toe with a twist: once a mark is placed it is hidden behind a "
                     "question mark. Remember who played where! Clicking an occupied cell is rejected "
                     "and you try again. Three in a row wins. All marks are revealed when the game "
                     "ends.");
    d.makeBoard = maker<MemoryBoard>();
    d.hasHidden = true;
    d.hidden = '?';
    d.revealOnFinish = true;
    d.randomWorks = true;
    d.defend = true;
    d.decorate = [](Matrix& m) { markRuns(m, 3); };
    return std::make_unique<Session<char>>(std::move(d));
}

std::unique_ptr<GameSession> makeMisere() {
    auto d = xoStyle("misere", "Misère Tic-Tac-Toe", "Three in a row loses!", "#F87171", "!X", 3, 3, ' ',
                     "Tic-Tac-Toe in reverse: if you complete three in a row you LOSE. Force your "
                     "opponent to finish a line. A full board with no line is a draw.");
    d.makeBoard = maker<MisereBoard>();
    d.copyBoard = copier<MisereBoard>();
    d.candidates = [](const bgf::Board<char>& b, char s) {
        std::vector<bgf::Move<char>> v;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                if (b.get_cell(r, c) == ' ') v.emplace_back(r, c, s);
        return v;
    };
    d.smart = [](const std::string& n, char s) { return std::make_shared<MisereSmartAI>(n, s); };
    d.decorate = [](Matrix& m) { markRuns(m, 3); };
    return std::make_unique<Session<char>>(std::move(d));
}

std::unique_ptr<GameSession> makeSUS() {
    auto d = xoStyle("sus", "SUS", "Spell S-U-S to score", "#34D399", "SUS", 3, 3, ' ',
                     "Player 1 always plays S and Player 2 always plays U. Every time you complete "
                     "S-U-S (row, column or diagonal) with the letter you just placed, you score a "
                     "point. When the board is full, the player with more points wins.");
    d.sym[0] = 'S';
    d.sym[1] = 'U';
    d.info.symbolLabel[0] = "S";
    d.info.symbolLabel[1] = "U";
    d.owner = [](char c) { return c == 'S' ? 1 : (c == 'U' ? 2 : 0); };
    d.makeBoard = maker<SUS_board>();
    d.randomWorks = true;
    d.smart = [](const std::string& n, char s) { return std::make_shared<SUS_AIPlayer>(n, s); };
    d.forcedOutcome = [](const bgf::Board<char>& b) {
        const auto* sus = dynamic_cast<const SUS_board*>(&b);
        if (!sus || b.get_n_moves() < 9) return Outcome::InProgress;
        const int s = sus->get_score('S'), u = sus->get_score('U');
        return s > u ? Outcome::Player1Wins : (u > s ? Outcome::Player2Wins : Outcome::Draw);
    };
    d.score = [](const bgf::Board<char>& b) {
        const auto* sus = dynamic_cast<const SUS_board*>(&b);
        if (!sus) return std::string();
        return "S: " + std::to_string(sus->get_score('S')) + "    U: " + std::to_string(sus->get_score('U'));
    };
    return std::make_unique<Session<char>>(std::move(d));
}

std::unique_ptr<GameSession> makeFour() {
    auto d = xoStyle("four", "Four in a Row", "Drop discs, connect four", "#60A5FA", "4", 6, 7, ' ',
                     "Take turns dropping a disc into one of the seven columns. The disc falls to the "
                     "lowest free slot. Connect four of your discs horizontally, vertically or "
                     "diagonally to win. A full board is a draw.");
    d.info.input = InputKind::Column;
    d.makeBoard = maker<Four_in_a_row_board>();
    d.randomWorks = true;
    d.smart = [](const std::string& n, char s) { return std::make_shared<Four_in_a_row_AIPlayer>(n, s); };
    d.decorate = [](Matrix& m) { markRuns(m, 4); };
    return std::make_unique<Session<char>>(std::move(d));
}

std::unique_ptr<GameSession> makeFive() {
    auto d = xoStyle("five", "5x5 Tic-Tac-Toe", "Most three-in-a-rows wins", "#F472B6", "5x5", 5, 5, ' ',
                     "Players fill a 5x5 board (24 moves in total). When the game ends, each player "
                     "scores one point for every three-in-a-row they made (lines may overlap). The "
                     "higher score wins.");
    d.makeBoard = maker<TicTacToe5x5Board>();
    d.copyBoard = copier<TicTacToe5x5Board>();
    d.candidates = [](const bgf::Board<char>& b, char s) {
        std::vector<bgf::Move<char>> v;
        for (int r = 0; r < 5; ++r)
            for (int c = 0; c < 5; ++c)
                if (b.get_cell(r, c) == ' ') v.emplace_back(r, c, s);
        return v;
    };
    d.evaluate = [](const std::vector<std::vector<char>>& m, char me) {
        return triples(m, me) - triples(m, me == 'X' ? 'O' : 'X');
    };
    d.score = [](const bgf::Board<char>& b) {
        const auto& m = b.get_board_matrix();
        return "X: " + std::to_string(triples(m, 'X')) + "    O: " + std::to_string(triples(m, 'O'));
    };
    return std::make_unique<Session<char>>(std::move(d));
}

std::unique_ptr<GameSession> makePyramid() {
    auto d = xoStyle("pyramid", "Pyramid Tic-Tac-Toe", "Win on a triangle board", "#FBBF24", "▲", 3, 5, '.',
                     "The board is a pyramid with 1, 3 and 5 cells. Make three in a row (across, down "
                     "the middle or along a slope) to win. If all nine cells are filled with no line "
                     "it is a draw.");
    d.makeBoard = maker<PyramidBoard>();
    d.playable = [](int r, int c) {
        if (r == 0) return c == 2;
        if (r == 1) return c >= 1 && c <= 3;
        return r == 2 && c >= 0 && c <= 4;
    };
    d.randomWorks = true;
    d.defend = true;
    d.decorate = [](Matrix& m) { markRuns(m, 3); };
    return std::make_unique<Session<char>>(std::move(d));
}

std::unique_ptr<GameSession> makeFourByFour() {
    auto d = xoStyle("fourbyfour", "4x4 Tic-Tac-Toe", "Slide your pieces", "#2DD4BF", "4x4", 4, 4, '.',
                     "Each player starts with four pieces on opposite edges. You do not place new "
                     "marks: on your turn you slide one of your pieces one step (up, down, left or "
                     "right) into an empty cell. The first player to line up three pieces in a row, "
                     "column or diagonal wins.");
    d.info.input = InputKind::Slide;
    d.makeBoard = maker<FourByFourBoard>();
    d.randomWorks = true;
    d.decorate = [](Matrix& m) { markRuns(m, 3); };
    return std::make_unique<Session<char>>(std::move(d));
}

std::unique_ptr<GameSession> makeUltimate() {
    auto d = xoStyle("ultimate", "Ultimate Tic-Tac-Toe", "Tic-Tac-Toe inside Tic-Tac-Toe", "#FB7185",
                     "9x9", 9, 9, '.',
                     "Nine small boards form one big board. The cell you pick inside a small board "
                     "decides which small board your opponent must play in next (if that board is "
                     "already decided they may play anywhere). Win a small board to claim it, and "
                     "claim three small boards in a row to win the game.");
    d.info.ultimate = true;
    d.makeBoard = maker<UltimateBoard>();
    d.randomWorks = true;
    return std::make_unique<Session<char>>(std::move(d));
}

std::unique_ptr<GameSession> makeDiamond() {
    auto d = xoStyle("diamond", "Diamond Tic-Tac-Toe", "A line of 3 and a line of 4", "#38BDF8", "◆", 5, 5,
                     '.',
                     "The board is a diamond with 13 cells. To win you need both a line of three and "
                     "a line of four made of your own marks. If all 13 cells are filled and nobody "
                     "has both, it is a draw.");
    d.makeBoard = maker<Diamond_board>();
    d.playable = [](int r, int c) { return std::abs(r - 2) + std::abs(c - 2) <= 2; };
    d.randomWorks = true;
    d.smart = [](const std::string& n, char s) { return std::make_shared<Diamond_Smart_AI>(n, s, 5); };
    d.decorate = [](Matrix& m) { markRuns(m, 4); };
    return std::make_unique<Session<char>>(std::move(d));
}

std::unique_ptr<GameSession> makeWord() {
    auto d = xoStyle("word", "Word Tic-Tac-Toe", "Complete a three-letter word", "#C084FC", "ABC", 3, 3,
                     ' ',
                     "On your turn pick any letter (A-Z) and place it in an empty cell. The first "
                     "player to complete a valid three-letter word (from dic.txt) in a row, column or "
                     "diagonal wins. A full board with no word is a draw.");
    d.info.pick = PickKind::Letter;
    d.info.needsDictionary = true;
    d.info.symbolLabel[0] = "Player 1";
    d.info.symbolLabel[1] = "Player 2";
    d.sym[0] = '1';
    d.sym[1] = '2';
    d.owner = nullptr;
    d.makeBoard = maker<word_tictactoe_board>();
    d.copyBoard = copier<word_tictactoe_board>();
    d.pickOptions = [](const bgf::Board<char>&) {
        std::vector<PickOption> v;
        for (char ch = 'A'; ch <= 'Z'; ++ch) v.push_back({ch, std::string(1, ch), true});
        return v;
    };
    d.candidates = [](const bgf::Board<char>& b, char) {
        std::vector<bgf::Move<char>> v;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                if (b.get_cell(r, c) == ' ')
                    for (char ch = 'A'; ch <= 'Z'; ++ch) v.emplace_back(r, c, ch);
        return v;
    };
    d.decorate = markWords;
    return std::make_unique<Session<char>>(std::move(d));
}

}  // namespace

// ---------------------------------------------------------------------------
// Registry
// ---------------------------------------------------------------------------
namespace {
struct Entry {
    const char* id;
    std::unique_ptr<GameSession> (*make)();
};
const std::vector<Entry>& registry() {
    static const std::vector<Entry> r = {
        {"numerical", makeNumerical}, {"memory", makeMemory},   {"misere", makeMisere},
        {"sus", makeSUS},             {"four", makeFour},       {"five", makeFive},
        {"pyramid", makePyramid},     {"fourbyfour", makeFourByFour},
        {"ultimate", makeUltimate},   {"diamond", makeDiamond}, {"word", makeWord},
    };
    return r;
}
}  // namespace

std::vector<GameInfo> allGames() {
    std::vector<GameInfo> out;
    for (const auto& e : registry()) out.push_back(e.make()->info());
    return out;
}

std::unique_ptr<GameSession> createSession(const std::string& id) {
    for (const auto& e : registry())
        if (id == e.id) return e.make();
    return nullptr;
}

}  // namespace gui
