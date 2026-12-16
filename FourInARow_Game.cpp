#include "FourInARow_Game.h"
#include <cstdlib>
#include <iostream>
#include <limits>

// ==================== FourInARowBoard ====================

// Start with an empty board: 6 rows and 7 columns
FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, ' ') {
}

// Starts from the bottom row and goes up until it finds an empty cell
int FourInARowBoard::find_empty_row(int column) const {
    for (int i = rows - 1; i >= 0; i--) {
        if (board[i][column] == ' ') {
            return i;
        }
    }
    return -1;  // the column is full
}

// Places a mark in the lowest empty cell of the chosen column.
// We use only the column of the move. The board finds the row by itself.
bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int column = move.get_y();

    // The column must be inside the board
    if (column < 0 || column >= columns) {
        return false;
    }

    // The column must not be full
    int row = find_empty_row(column);
    if (row == -1) {
        return false;
    }

    board[row][column] = move.get_symbol();
    n_moves++;
    return true;
}

// Removes the top mark of the column (used by the AI)
bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    int column = move.get_y();

    if (column < 0 || column >= columns) {
        return false;
    }

    // Go down from the top. The first mark we find is the last one placed.
    for (int i = 0; i < rows; i++) {
        if (board[i][column] != ' ') {
            board[i][column] = ' ';
            n_moves--;
            return true;
        }
    }
    return false;  // the column is empty, nothing to remove
}

// Checks 4 cells in one direction, starting from (x, y)
bool FourInARowBoard::has_four(int x, int y, int step_x, int step_y, char symbol) const {
    for (int i = 0; i < 4; i++) {
        int row = x + i * step_x;
        int column = y + i * step_y;

        if (!in_bounds(row, column) || board[row][column] != symbol) {
            return false;
        }
    }
    return true;
}

// Tries every cell as the start of a line of 4
bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (has_four(i, j, 0, 1, symbol)) {   // horizontal: go right
                return true;
            }
            if (has_four(i, j, 1, 0, symbol)) {   // vertical: go down
                return true;
            }
            if (has_four(i, j, 1, 1, symbol)) {   // diagonal: go down and right
                return true;
            }
            if (has_four(i, j, 1, -1, symbol)) {  // diagonal: go down and left
                return true;
            }
        }
    }
    return false;
}

// Draw: all 42 cells are full and the player did not win
bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns && !is_win(player);
}

// Makes a copy of the board (the AI tries its moves on the copy)
std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return std::make_unique<FourInARowBoard>(*this);
}

// Every column that is not full is a valid move (7 moves at most)
std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int j = 0; j < columns; j++) {
        int row = find_empty_row(j);
        if (row != -1) {
            moves.push_back(bgf::Move<char>(row, j, symbol));
        }
    }
    return moves;
}

// ==================== FourInARowAIPlayer ====================

FourInARowAIPlayer::FourInARowAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
    max_depth = 4;  // the full game is too long to search, so we stop early
}

// Returns the letter of the other player
char FourInARowAIPlayer::opponent_symbol() const {
    if (symbol == 'X') {
        return 'O';
    }
    return 'X';
}

// Looks ahead and returns a score for the board:
//  positive = the AI wins,  negative = the AI loses,  0 = draw or not known yet
int FourInARowAIPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool my_turn) const {
    // is_win needs a Player, so we make a temporary one for the opponent
    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    // "*this" is the AI player itself
    if (sim_board.is_win(*this)) {
        return 10 - depth;  // a faster win has a higher score
    }
    if (sim_board.is_win(opponent)) {
        return depth - 10;  // a later loss is better than a fast one
    }
    if (sim_board.is_draw(*this)) {
        return 0;
    }
    if (depth == max_depth) {
        return 0;  // stop here, we do not know who will win
    }

    if (my_turn) {
        // AI's turn: choose the HIGHEST score
        int best_score = -100;
        std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(symbol);

        for (int i = 0; i < (int)moves.size(); i++) {
            sim_board.update_board(moves[i]);                  // try the move
            int score = minimax(sim_board, depth + 1, false);  // look ahead
            sim_board.undo_move(moves[i]);                     // take the move back

            if (score > best_score) {
                best_score = score;
            }
        }
        return best_score;
    }
    else {
        // Opponent's turn: choose the LOWEST score (worst for the AI)
        int best_score = 100;
        std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(opponent_symbol());

        for (int i = 0; i < (int)moves.size(); i++) {
            sim_board.update_board(moves[i]);
            int score = minimax(sim_board, depth + 1, true);
            sim_board.undo_move(moves[i]);

            if (score < best_score) {
                best_score = score;
            }
        }
        return best_score;
    }
}

// Tries every column and returns the one with the best score
std::optional<bgf::Move<char>> FourInARowAIPlayer::choose_move() {
    if (boardPtr == nullptr) {
        return std::nullopt;  // no board = no move
    }

    // Work on a copy so the real board does not change
    std::unique_ptr<bgf::Board<char>> sim_board = boardPtr->clone();
    std::vector<bgf::Move<char>> moves = sim_board->get_valid_moves(symbol);
    if (moves.empty()) {
        return std::nullopt;
    }

    int best_score = -100;
    int best_distance = 100;  // how far the best column is from the middle
    int best_index = 0;

    for (int i = 0; i < (int)moves.size(); i++) {
        sim_board->update_board(moves[i]);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(moves[i]);

        // Column 3 is the middle. It is part of more lines, so it is stronger.
        int distance = std::abs(moves[i].get_y() - 3);

        // Take the higher score. If the scores are equal, take the column closer to the middle.
        if (score > best_score || (score == best_score && distance < best_distance)) {
            best_score = score;
            best_distance = distance;
            best_index = i;
        }
    }
    return moves[best_index];
}

// ==================== FourInARowConsoleUI ====================

// 3 is the width of each cell on the screen
FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// Asks for the name and type, then creates the right kind of player
std::shared_ptr<bgf::Player<char>> FourInARowConsoleUI::create_player(std::string label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::RANDOM) {
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    }
    if (type == bgf::PlayerType::AI) {
        return std::make_shared<FourInARowAIPlayer>(name, symbol);
    }
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}

// Player 1 gets 'X' and Player 2 gets 'O'
std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    players[0] = create_player("Player X", 'X');
    players[1] = create_player("Player O", 'O');
    return players;
}

// Asks the human for a column only
std::optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int column;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter a column (0 to 6): ";

    // Repeat until the input is a number from 0 to 6
    while (!(std::cin >> column) || column < 0 || column > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter a number between 0 and 6: ";
    }

    // The row is 0 here because the board finds the real row by itself
    return bgf::Move<char>(0, column, player.get_symbol());
}
