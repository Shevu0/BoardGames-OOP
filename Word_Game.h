#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

// =====================================================================
// Word Tic-Tac-Toe
//
// 3x3 board. On each turn a player puts ONE letter (A-Z) in an empty
// square; letters already on the board can be used by both players.
// The first player to complete a valid 3-letter word (from dic.txt)
// horizontally, vertically or diagonally wins.
// Words are read left->right, top->bottom, and diagonals from the top.
// Board full with no word = draw.
// =====================================================================

// ------------------------- The Board -------------------------
class WordBoard : public bgf::Board<char> {
private:
    static const char BLANK = ' ';

    // All valid words, loaded once from dic.txt and shared by every board
    static const std::unordered_set<std::string>& dictionary();

public:
    WordBoard();

    static bool dictionary_loaded();
    static bool is_word(const std::string& w);

    // True if any full row / column / diagonal spells a word
    bool has_word() const;

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    // Every empty square with every letter A-Z (the symbol is ignored)
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// ------------------------- Smart AI Player -------------------------
// 1. If some move completes a word -> play it and win.
// 2. Otherwise prefer a "safe" move: one after which the opponent
//    has no winning reply.
// 3. If every move is unsafe, play any move.
class WordAIPlayer : public bgf::Player<char> {
private:
    static bool has_winning_move(WordBoard& board);

public:
    WordAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// ------------------------- Console UI -------------------------
class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
