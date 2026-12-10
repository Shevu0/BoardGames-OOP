#pragma once
// ======================================================================
//  Misere Tic-Tac-Toe  (Game #5)
//  Rules: 3x3 board. Whoever makes 3 of their OWN marks in a line LOSES.
//         Board full with nobody making a line -> draw.
//  Built on BoardGame_Framework.h without changing it (Open/Closed principle).
// ======================================================================
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// ---------------- Board: holds the grid and the rules ----------------
class MisereBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    bool has_line(char s) const;   // helper: does symbol s have 3 in a line?

public:
    MisereBoard();

    bool update_board(const bgf::Move<char>& move) override;  // place a mark
    bool undo_move(const bgf::Move<char>& move) override;     // remove a mark (used by AI)
    bool is_win(const bgf::Player<char>& player) const override;   // always false in Misere
    bool is_lose(const bgf::Player<char>& player) const override;  // 3 in a line = you lose
    bool is_draw(const bgf::Player<char>& player) const override;  // full board, no loser

    std::unique_ptr<bgf::Board<char>> clone() const override;               // copy for AI
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override; // empty cells
};

// ---------------- Smart AI player (minimax) ----------------
class MisereMinimaxPlayer : public bgf::Player<char> {
private:
    char other() const;   // the opponent's symbol
    int minimax(bgf::Board<char>& b, int depth, bool myTurn) const;

public:
    MisereMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

// ---------------- Console UI: input/output only ----------------
class MisereConsoleUI : public bgf::ConsoleUI<char> {
public:
    MisereConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
