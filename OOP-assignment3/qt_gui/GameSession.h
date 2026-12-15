// GameSession.h
// Qt-free bridge between the Qt widgets and the existing games.
// Every game is wrapped in a GameSession, which owns a bgf::GameEngine
// (ui = nullptr, exactly like the Win32 version) and answers the questions
// a GUI asks: what do I draw, whose turn is it, what happens on this click?
#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace gui {

enum class Kind { Human, Random, Smart };

// How the human plays: click a cell, click a column, or click a piece then a target.
enum class InputKind { Cell, Column, Slide };

// Some games need an extra choice before clicking a cell.
enum class PickKind { None, Letter, Number };

enum class Outcome { InProgress, Player1Wins, Player2Wins, Draw };

struct PlayerSetup {
    std::string name;
    Kind kind = Kind::Human;
};

struct CellView {
    std::string text;        // "X", "O", "7", "?", "" (empty)
    bool playable = true;    // false = not part of the board (pyramid / diamond corners)
    int owner = 0;           // 0 neutral, 1 first player, 2 second player
    bool hidden = false;     // Memory game: occupied but hidden
    bool highlight = false;  // part of the winning line
    bool selected = false;   // selected piece (4x4)
    bool target = false;     // valid destination for the selected piece (4x4)
};

struct PickOption {
    int value;
    std::string label;
    bool enabled;
};

struct GameInfo {
    std::string id;
    std::string title;
    std::string tagline;
    std::string rules;
    std::string accent;   // "#rrggbb"
    std::string glyph;    // short text drawn on the menu card
    int rows = 3;
    int cols = 3;
    InputKind input = InputKind::Cell;
    PickKind pick = PickKind::None;
    std::string symbolLabel[2];  // "X"/"O", "S"/"U", "Odd"/"Even" ...
    bool needsDictionary = false;
    bool ultimate = false;       // draws 3x3 blocks
};

struct SubBoardInfo {
    int owner[3][3] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}};  // 0 open, 1/2 won, 3 full
    int activeRow = -1;
    int activeCol = -1;
};

class GameSession {
public:
    virtual ~GameSession() = default;

    virtual const GameInfo& info() const = 0;
    virtual void start(const PlayerSetup& p1, const PlayerSetup& p2) = 0;

    virtual std::vector<std::vector<CellView>> view() const = 0;
    virtual Outcome outcome() const = 0;
    virtual std::string statusText() const = 0;
    virtual int currentPlayer() const = 0;  // 0 or 1
    virtual std::string playerName(int i) const = 0;
    virtual bool currentIsHuman() const = 0;

    virtual bool click(int row, int col) = 0;  // human input, true if the board changed
    virtual bool computerStep() = 0;           // lets the computer play one move

    virtual std::string message() const = 0;   // last error ("Invalid move")
    virtual std::string hint() const = 0;      // what the human should do now
    virtual std::string scoreText() const = 0; // live score (SUS, 5x5), may be empty

    virtual std::vector<PickOption> pickOptions() const = 0;
    virtual int pick() const = 0;
    virtual void setPick(int value) = 0;

    virtual std::optional<std::pair<int, int>> lastMove() const = 0;
    virtual SubBoardInfo subBoards() const = 0;
};

std::vector<GameInfo> allGames();
std::unique_ptr<GameSession> createSession(const std::string& id);

}  // namespace gui
