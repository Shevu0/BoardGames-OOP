#include "Pyramid_Game.h"
#include <iostream>
#include <limits>

// =====================================================================
//                             PyramidBoard
// =====================================================================

// Make a 3x5 grid, fill everything with WALL, then
// open (set to BLANK) only the squares that belong to the pyramid.
PyramidBoard::PyramidBoard()
    : bgf::Board<char>(3, 5, WALL) {

    // Top: 1 square
    board[0][2] = BLANK;

    // Middle: 3 squares
    board[1][1] = BLANK;
    board[1][2] = BLANK;
    board[1][3] = BLANK;

    // Base: 5 squares
    for (int j = 0; j < 5; j++) {
        board[2][j] = BLANK;
    }
}

// Place a symbol in an empty pyramid square.
bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    // Must be inside the grid
    if (!in_bounds(x, y)) {
        return false;
    }

    // Must be an empty square
    // (this also rejects WALL squares and squares already used)
    if (board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = move.get_symbol();
    n_moves++;
    return true;
}

// Remove a symbol (used by the AI to "take back" a move).
bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y)) {
        return false;
    }

    board[x][y] = BLANK;
    n_moves--;
    return true;
}

// Check all the winning lines of the pyramid.
// There are only 7 lines of 3 squares, so we just list them all.
// Each line is written as: row1, col1, row2, col2, row3, col3
bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    int lines[7][6] = {
        { 1, 1,  1, 2,  1, 3 },   // middle row
        { 2, 0,  2, 1,  2, 2 },   // base: left three
        { 2, 1,  2, 2,  2, 3 },   // base: middle three
        { 2, 2,  2, 3,  2, 4 },   // base: right three
        { 0, 2,  1, 2,  2, 2 },   // vertical line from the top
        { 0, 2,  1, 1,  2, 0 },   // diagonal going down-left
        { 0, 2,  1, 3,  2, 4 }    // diagonal going down-right
    };

    for (int i = 0; i < 7; i++) {
        char a = board[lines[i][0]][lines[i][1]];
        char b = board[lines[i][2]][lines[i][3]];
        char c = board[lines[i][4]][lines[i][5]];

        if (a == s && b == s && c == s) {
            return true;
        }
    }
    return false;
}

// Draw = all 9 squares are full and nobody won.
bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

// Copy of the board (the AI plays on the copy).
std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}

// Every empty pyramid square is a valid move.
std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == BLANK) {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}

// =====================================================================
//                         PyramidMinimaxPlayer
// =====================================================================

PyramidMinimaxPlayer::PyramidMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char PyramidMinimaxPlayer::opponent_symbol() const {
    if (symbol == 'X') {
        return 'O';
    }
    return 'X';
}

// Minimax: positive score = good for the AI, negative = good for the opponent.
int PyramidMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    // Temporary players just so we can call is_win()
    bgf::Player<char> me(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    // Winning sooner is better, losing later is better
    if (sim_board.is_win(me)) return 10 - depth;
    if (sim_board.is_win(opponent)) return depth - 10;

    // Board full and nobody won -> draw
    if (sim_board.is_draw(me)) return 0;

    if (is_maximizing) {
        // AI's turn: choose the HIGHEST score
        std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(symbol);

        int best_score = -1000;
        for (int k = 0; k < (int)moves.size(); k++) {
            sim_board.update_board(moves[k]);
            int score = minimax(sim_board, depth + 1, false);
            sim_board.undo_move(moves[k]);

            if (score > best_score) {
                best_score = score;
            }
        }
        return best_score;
    }
    else {
        // Opponent's turn: assume they choose the LOWEST score
        std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(opponent_symbol());

        int best_score = 1000;
        for (int k = 0; k < (int)moves.size(); k++) {
            sim_board.update_board(moves[k]);
            int score = minimax(sim_board, depth + 1, true);
            sim_board.undo_move(moves[k]);

            if (score < best_score) {
                best_score = score;
            }
        }
        return best_score;
    }
}

// Try every possible move and keep the one with the best score.
std::optional<bgf::Move<char>> PyramidMinimaxPlayer::choose_move() {
    const bgf::Board<char>* real_board = get_board_ptr();
    if (real_board == nullptr) return std::nullopt;

    // Work on a copy so the real board is never touched
    std::unique_ptr<bgf::Board<char>> sim_board = real_board->clone();

    std::vector<bgf::Move<char>> moves = sim_board->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    int best_score = -1000;
    int best_index = 0;

    for (int k = 0; k < (int)moves.size(); k++) {
        sim_board->update_board(moves[k]);
        int score = minimax(*sim_board, 1, false);
        sim_board->undo_move(moves[k]);

        if (score > best_score) {
            best_score = score;
            best_index = k;
        }
    }

    return moves[best_index];
}
