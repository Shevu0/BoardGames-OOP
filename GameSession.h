#pragma once

// =====================================================================
// GameSession: the bridge between the game classes and the Qt GUI.
//
// The GUI does not know about boards of char or int, X/O symbols,
// letters or numbers. It only asks a GameSession:
//   - what to draw in each cell        -> cell()
//   - what the player may pick         -> choices()  (letters / numbers)
//   - "the user clicked here"          -> play()
//   - "let the computer move"          -> play_ai()
//
// EngineSession<T> implements this on top of bgf::GameEngine<T>, so the
// same GUI works for every game, whatever the board type is.
// =====================================================================

#include "BoardGame_Framework.h"

#include <array>
#include <cctype>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// How a human gives a move in this game
enum class InputKind {
    Cell,        // click a square
    Column,      // click anywhere in a column (Four-in-a-row)
    MovePiece    // click one of your tokens, then the square to move it to (4x4)
};

enum class CellKind {
    Empty,       // free square
    Wall,        // not part of the board (Pyramid / Diamond)
    Hidden,      // a mark that is hidden from the players (Memory)
    Mark,        // a normal mark
    Fading       // a mark that disappears after the next move (Infinity)
};

struct CellView {
    std::string text;
    CellKind kind = CellKind::Empty;
    int owner = -1;              // 0 = player 1, 1 = player 2, -1 = nobody (e.g. word letters)
};

// One letter / number the human can choose before clicking a square
struct Choice {
    std::string label;
    int value;
};

struct PlayerConfig {
    std::string name;
    bgf::PlayerType type = bgf::PlayerType::HUMAN;
};

using Square = std::pair<int, int>;

// --------------------------------------------------------------------
//                     What the GUI talks to
// --------------------------------------------------------------------
class GameSession {
public:
    virtual ~GameSession() = default;

    virtual int rows() const = 0;
    virtual int cols() const = 0;
    virtual CellView cell(int r, int c) const = 0;

    virtual int current_index() const = 0;               // 0 or 1
    virtual bool current_is_human() const = 0;
    virtual std::string player_name(int i) const = 0;
    virtual std::string player_symbol(int i) const = 0;

    virtual std::vector<Choice> choices() const = 0;      // empty if nothing to pick
    virtual bool can_pick_up(int r, int c) const = 0;     // MovePiece: is it my token?

    // Human move. `choice` is the selected letter/number (ignored if none),
    // `from` is the picked-up token (MovePiece games only).
    virtual bool play(int r, int c, int choice, std::optional<Square> from) = 0;
    virtual bool play_ai() = 0;

    virtual bool is_over() const = 0;
    virtual std::string result_message() const = 0;
    virtual std::string extra_info() const = 0;          // scores etc. (may be empty)
};

// --------------------------------------------------------------------
//              GameSession built on top of bgf::GameEngine<T>
// --------------------------------------------------------------------
template <typename T>
class EngineSession : public GameSession {
public:
    using BoardPtr = std::shared_ptr<bgf::Board<T>>;
    using Players = std::array<std::shared_ptr<bgf::Player<T>>, 2>;

    // The small parts that differ from game to game
    struct Hooks {
        // Build the Move for a human click (default: place own symbol on the square)
        std::function<bgf::Move<T>(int r, int c, int choice, std::optional<Square> from, const bgf::Player<T>&)> make_move;
        // Letters / numbers the current player may choose from
        std::function<std::vector<Choice>(const bgf::Board<T>&, const bgf::Player<T>&)> choices;
        // Extra text such as the score
        std::function<std::string(const bgf::Board<T>&)> extra_info;
        // Memory game: '#' means "hidden mark"; the real board is shown at the end
        bool hidden_marks = false;
    };

    EngineSession(BoardPtr board, Players players, Hooks hooks = {})
        : board(board), players(players), hooks(std::move(hooks)),
          engine(board, players, nullptr) {
    }

    int rows() const override { return board->get_rows(); }
    int cols() const override { return board->get_columns(); }

    CellView cell(int r, int c) const override {
        // In the Memory game the real marks are revealed when the game is over
        bool reveal = hooks.hidden_marks && is_over();
        T value = reveal ? board->get_cell(r, c) : board->get_display_matrix()[r][c];
        return to_view(value);
    }

    int current_index() const override {
        return (&engine.get_current_player() == players[0].get()) ? 0 : 1;
    }

    bool current_is_human() const override {
        return engine.get_current_player().get_type() == bgf::PlayerType::HUMAN;
    }

    std::string player_name(int i) const override { return players[i]->get_name(); }

    std::string player_symbol(int i) const override {
        if constexpr (std::is_same_v<T, char>) {
            return std::string(1, players[i]->get_symbol());
        }
        else {
            return std::to_string(players[i]->get_symbol());
        }
    }

    std::vector<Choice> choices() const override {
        if (!hooks.choices) return {};
        return hooks.choices(*board, engine.get_current_player());
    }

    bool can_pick_up(int r, int c) const override {
        return board->in_bounds(r, c) && board->get_cell(r, c) == engine.get_current_player().get_symbol();
    }

    bool play(int r, int c, int choice, std::optional<Square> from) override {
        if (is_over() || !current_is_human()) return false;

        const bgf::Player<T>& player = engine.get_current_player();
        bgf::Move<T> move = hooks.make_move
            ? hooks.make_move(r, c, choice, from, player)
            : bgf::Move<T>(r, c, player.get_symbol());
        return engine.submit_move(move);
    }

    bool play_ai() override { return engine.step_ai(); }

    bool is_over() const override { return engine.get_status() != bgf::GameStatus::IN_PROGRESS; }
    std::string result_message() const override { return engine.get_status_message(); }

    std::string extra_info() const override {
        return hooks.extra_info ? hooks.extra_info(*board) : std::string();
    }

private:
    BoardPtr board;
    Players players;
    Hooks hooks;
    bgf::GameEngine<T> engine;

    // Which player (0 / 1) uses this symbol, or -1
    int owner_of(T value) const {
        for (int i = 0; i < 2; i++) {
            if (players[i]->get_symbol() == value) return i;
        }
        return -1;
    }

    CellView to_view(T value) const {
        CellView v;
        if constexpr (std::is_same_v<T, int>) {
            // Numerical game: 0 = empty, odd numbers = player 1, even = player 2
            if (value == 0) return v;
            v.text = std::to_string(value);
            v.kind = CellKind::Mark;
            v.owner = (value % 2 == 1) ? 0 : 1;
        }
        else {
            unsigned char ch = static_cast<unsigned char>(value);
            if (value == ' ') return v;
            if (value == '#') {
                v.kind = hooks.hidden_marks ? CellKind::Hidden : CellKind::Wall;
                v.text = hooks.hidden_marks ? "?" : "";
                return v;
            }
            if (std::islower(ch)) {
                // Lower case = a mark about to vanish (Infinity Tic-Tac-Toe)
                char upper = static_cast<char>(std::toupper(ch));
                v.text = std::string(1, upper);
                v.kind = CellKind::Fading;
                v.owner = owner_of(upper);
                return v;
            }
            v.text = std::string(1, value);
            v.kind = CellKind::Mark;
            v.owner = owner_of(value);
        }
        return v;
    }
};

// Create a Human / Random / Smart AI player. AIPlayer is the game's own AI class.
template <typename T, typename AIPlayer>
std::shared_ptr<bgf::Player<T>> make_player(const PlayerConfig& cfg, T symbol) {
    switch (cfg.type) {
    case bgf::PlayerType::RANDOM:
        return std::make_shared<bgf::RandomPlayer<T>>(cfg.name, symbol);
    case bgf::PlayerType::AI:
        return std::make_shared<AIPlayer>(cfg.name, symbol);
    case bgf::PlayerType::HUMAN:
    default:
        return std::make_shared<bgf::Player<T>>(cfg.name, symbol, bgf::PlayerType::HUMAN);
    }
}
