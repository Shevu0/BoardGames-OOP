#include "SUS_Game.h"
#include <iostream>
#include <limits>

// ==================== SUSBoard ====================

// Start with an empty 3x3 board and no points
SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, ' ') {
    s_score = 0;
    u_score = 0;
}

// Returns true if the 3 letters are S, U, S in this order
bool SUSBoard::is_sus(char a, char b, char c) const {
    return a == 'S' && b == 'U' && c == 'S';
}

// Counts all the S-U-S lines on the board (3 rows, 3 columns, 2 diagonals)
int SUSBoard::count_sus() const {
    int count = 0;

    for (int i = 0; i < 3; i++) {
        // row i
        if (is_sus(board[i][0], board[i][1], board[i][2])) {
            count++;
        }
        // column i
        if (is_sus(board[0][i], board[1][i], board[2][i])) {
            count++;
        }
    }

    // the two diagonals
    if (is_sus(board[0][0], board[1][1], board[2][2])) {
        count++;
    }
    if (is_sus(board[0][2], board[1][1], board[2][0])) {
        count++;
    }

    return count;
}

// Returns the points of the player who uses this letter
int SUSBoard::get_score(char symbol) const {
    if (symbol == 'S') {
        return s_score;
    }
    return u_score;
}

// Places a letter on the board and gives points to the player who placed it
bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = move.get_symbol();

    // The cell must be inside the board and empty
    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }

    // Count the S-U-S lines before and after placing the letter.
    // The difference is the number of NEW lines = points of this move.
    int before = count_sus();
    board[x][y] = letter;
    n_moves++;
    int after = count_sus();
    int points = after - before;

    if (letter == 'S') {
        s_score = s_score + points;
    }
    else {
        u_score = u_score + points;
    }
    return true;
}

// Removes a letter and takes back its points (used by the AI)
bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    // There must be a letter to remove
    if (!in_bounds(x, y) || board[x][y] == ' ') {
        return false;
    }

    // The opposite of update_board
    char letter = board[x][y];
    int before = count_sus();
    board[x][y] = ' ';
    n_moves--;
    int after = count_sus();
    int points = before - after;

    if (letter == 'S') {
        s_score = s_score - points;
    }
    else {
        u_score = u_score - points;
    }
    return true;
}

// Win: the board is full and this player has MORE points
bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) {
        return false;
    }
    if (player.get_symbol() == 'S') {
        return s_score > u_score;
    }
    return u_score > s_score;
}

// Lose: the board is full and this player has FEWER points.
// We need it because 'S' always plays the last move, but 'U' may have more points.
bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 9) {
        return false;
    }
    if (player.get_symbol() == 'S') {
        return s_score < u_score;
    }
    return u_score < s_score;
}

// Draw: the board is full and the points are equal.
// The player is not needed here, so the parameter has no name.
bool SUSBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 9 && s_score == u_score;
}

// Makes a copy of the board (the AI tries its moves on the copy)
std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

// Every empty cell is a valid move
std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == ' ') {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}

// ==================== SUSMinimaxPlayer ====================

SUSMinimaxPlayer::SUSMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

// Plays the game to the end in every possible way and returns the result:
//  1 = the AI wins,  -1 = the AI loses,  0 = draw
int SUSMinimaxPlayer::minimax(bgf::Board<char>& sim_board, bool my_turn) const {
    // Stop when the game is over. "*this" is the AI player itself.
    if (sim_board.is_win(*this)) {
        return 1;
    }
    if (sim_board.is_lose(*this)) {
        return -1;
    }
    if (sim_board.is_draw(*this)) {
        return 0;
    }

    if (my_turn) {
        // AI's turn: choose the HIGHEST score
        int best_score = -2;
        std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(symbol);

        for (int i = 0; i < (int)moves.size(); i++) {
            sim_board.update_board(moves[i]);        // try the move
            int score = minimax(sim_board, false);   // see how the game ends
            sim_board.undo_move(moves[i]);           // take the move back

            if (score > best_score) {
                best_score = score;
            }
            if (best_score == 1) {
                break;  // a win is the best result, no need to continue
            }
        }
        return best_score;
    }
    else {
        // Opponent's turn: he chooses the LOWEST score (worst for the AI)
        char opponent = 'S';
        if (symbol == 'S') {
            opponent = 'U';
        }

        int best_score = 2;
        std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(opponent);

        for (int i = 0; i < (int)moves.size(); i++) {
            sim_board.update_board(moves[i]);
            int score = minimax(sim_board, true);
            sim_board.undo_move(moves[i]);

            if (score < best_score) {
                best_score = score;
            }
            if (best_score == -1) {
                break;  // the worst result for the AI, no need to continue
            }
        }
        return best_score;
    }
}

// Tries every move and returns the one with the best score
std::optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move() {
    if (boardPtr == nullptr) {
        return std::nullopt;  // no board = no move
    }

    // Work on a copy so the real board does not change
    std::unique_ptr<bgf::Board<char>> sim_board = boardPtr->clone();
    std::vector<bgf::Move<char>> moves = sim_board->get_valid_moves(symbol);
    if (moves.empty()) {
        return std::nullopt;
    }

    int best_score = -2;
    int best_index = 0;

    for (int i = 0; i < (int)moves.size(); i++) {
        sim_board->update_board(moves[i]);
        int score = minimax(*sim_board, false);
        sim_board->undo_move(moves[i]);

        if (score > best_score) {
            best_score = score;
            best_index = i;
        }
    }
    return moves[best_index];
}
