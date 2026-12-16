#include "FourByFour_Game.h"
#include <cstdlib>   // for abs()
#include <iostream>
#include <limits>

// =====================================================================
//                            FourByFourBoard
// =====================================================================

// Build a 4x4 board and put the starting tokens on it:
//   row 0:  O X O X
//   row 3:  X O X O
FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {

    board[0][0] = 'O';  board[0][1] = 'X';  board[0][2] = 'O';  board[0][3] = 'X';
    board[3][0] = 'X';  board[3][1] = 'O';  board[3][2] = 'X';  board[3][3] = 'O';
}

// A move here means: take my token from (from_x, from_y) and put it on (x, y).
bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    // Every move in this game must say where the token comes from
    if (!move.has_origin()) {
        return false;
    }

    int from_x = move.get_origin()->first;
    int from_y = move.get_origin()->second;
    int to_x = move.get_x();
    int to_y = move.get_y();
    char sym = move.get_symbol();

    // 1) Both squares must be inside the board
    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) {
        return false;
    }

    // 2) The "from" square must hold the player's own token
    if (board[from_x][from_y] != sym) {
        return false;
    }

    // 3) The "to" square must be empty
    if (board[to_x][to_y] != BLANK) {
        return false;
    }

    // 4) Only ONE step up/down/left/right (no diagonal, no jumping)
    int distance = abs(from_x - to_x) + abs(from_y - to_y);
    if (distance != 1) {
        return false;
    }

    // Everything is OK -> move the token
    board[from_x][from_y] = BLANK;
    board[to_x][to_y] = sym;
    n_moves++;
    return true;
}

// Undo a move: put the token back where it came from (used by the AI).
bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) {
        return false;
    }

    int from_x = move.get_origin()->first;
    int from_y = move.get_origin()->second;
    int to_x = move.get_x();
    int to_y = move.get_y();

    board[to_x][to_y] = BLANK;
    board[from_x][from_y] = move.get_symbol();
    n_moves--;
    return true;
}

// Helper: are the three cells all equal to s?
bool FourByFourBoard::three_same(char a, char b, char c, char s) const {
    return a == s && b == s && c == s;
}

// Check every possible line of 3 on the 4x4 board.
bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // Horizontal lines (a row of 4 has 2 possible lines of 3)
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 2; j++) {
            if (three_same(board[i][j], board[i][j + 1], board[i][j + 2], s)) {
                return true;
            }
        }
    }

    // Vertical lines
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 4; j++) {
            if (three_same(board[i][j], board[i + 1][j], board[i + 2][j], s)) {
                return true;
            }
        }
    }

    // Diagonal lines going down-right  ( \ )
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            if (three_same(board[i][j], board[i + 1][j + 1], board[i + 2][j + 2], s)) {
                return true;
            }
        }
    }

    // Diagonal lines going down-left  ( / )
    for (int i = 0; i < 2; i++) {
        for (int j = 2; j < 4; j++) {
            if (three_same(board[i][j], board[i + 1][j - 1], board[i + 2][j - 2], s)) {
                return true;
            }
        }
    }

    return false;
}

// The game is a draw if:
//  - we reached the move limit, OR
//  - the next player has no legal move (all their tokens are blocked).
bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) {
        return false;
    }

    if (n_moves >= MAX_MOVES) {
        return true;
    }

    // Find the other player's symbol
    char other;
    if (player.get_symbol() == 'X') {
        other = 'O';
    }
    else {
        other = 'X';
    }

    // If the other player can't move, the game can't continue
    if (get_valid_moves(other).empty()) {
        return true;
    }

    return false;
}

// Make a copy of the board (the AI plays on the copy, not the real board)
std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

// List every legal move for a symbol:
// for each of its tokens, try stepping up, down, left and right.
std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    // The 4 directions: up, down, left, right
    int dx[4] = { -1, 1, 0, 0 };
    int dy[4] = { 0, 0, -1, 1 };

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {

            // Skip squares that are not this player's token
            if (board[i][j] != symbol) {
                continue;
            }

            for (int d = 0; d < 4; d++) {
                int new_x = i + dx[d];
                int new_y = j + dy[d];

                if (in_bounds(new_x, new_y) && board[new_x][new_y] == BLANK) {
                    // Move(to_x, to_y, symbol, from_x, from_y)
                    moves.push_back(bgf::Move<char>(new_x, new_y, symbol, i, j));
                }
            }
        }
    }
    return moves;
}

// =====================================================================
//                          FourByFourAIPlayer
// =====================================================================

FourByFourAIPlayer::FourByFourAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char FourByFourAIPlayer::opponent_symbol() const {
    if (symbol == 'X') {
        return 'O';
    }
    return 'X';
}

// Minimax: try moves, see what happens, pick the best.
// Positive score = good for the AI, negative = good for the opponent.
int FourByFourAIPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    // Temporary players just so we can call is_win()
    bgf::Player<char> me(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    // Winning sooner is better, losing later is better
    if (sim_board.is_win(me)) return 100 - depth;
    if (sim_board.is_win(opponent)) return depth - 100;

    // Stop looking deeper: call it a neutral position
    if (depth >= MAX_DEPTH) return 0;

    if (is_maximizing) {
        // AI's turn: choose the HIGHEST score
        std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(symbol);
        if (moves.empty()) return 0;   // AI is blocked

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
        if (moves.empty()) return 0;   // Opponent is blocked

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

// Try every move the AI can make and keep the one with the best score.
std::optional<bgf::Move<char>> FourByFourAIPlayer::choose_move() {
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

// =====================================================================
//                          FourByFourConsoleUI
// =====================================================================

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// Create one player (asks for name and type)
std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    char symbols[2] = { 'X', 'O' };
    std::string labels[2] = { "Player X", "Player O" };

    for (int i = 0; i < 2; i++) {
        std::string name = prompt_player_name(labels[i]);
        bgf::PlayerType type = prompt_player_type(labels[i]);

        if (type == bgf::PlayerType::RANDOM) {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        }
        else if (type == bgf::PlayerType::AI) {
            players[i] = std::make_shared<FourByFourAIPlayer>(name, symbols[i]);
        }
        else {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        }
    }
    return players;
}

// Ask the human which token to move and where to put it.
std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int from_x, from_y, to_x, to_y;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << ")\n";

    std::cout << "Token to move   - enter row and column (0 to 3): ";
    while (!(std::cin >> from_x >> from_y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Please enter two numbers: ";
    }

    std::cout << "Move it to      - enter row and column (0 to 3): ";
    while (!(std::cin >> to_x >> to_y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Please enter two numbers: ";
    }

    // The board checks if the move is legal.
    // If not, the game engine prints "Invalid move. Try again."
    return bgf::Move<char>(to_x, to_y, player.get_symbol(), from_x, from_y);
}
