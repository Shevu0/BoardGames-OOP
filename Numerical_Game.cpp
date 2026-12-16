#include "Numerical_Game.h"
#include <iostream>
#include <limits>

// ==================== NumericalBoard ====================

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, EMPTY) {
}

// Returns true if this number is already placed somewhere on the board
bool NumericalBoard::is_number_used(int number) const {
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
            if (board[i][j] == number) {
                return true;
            }
        }
    }
    return false;
}

// A line wins only if all 3 cells are filled AND the sum is 15
bool NumericalBoard::is_line_15(int a, int b, int c) const {
    if (a == EMPTY || b == EMPTY || c == EMPTY) {
        return false;
    }
    return a + b + c == 15;
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int number = move.get_symbol();

    // 1. Cell must be on the board and empty
    if (!in_bounds(x, y) || board[x][y] != EMPTY) {
        return false;
    }

    // 2. Number must be between 1 and 9 and not used before
    if (number < 1 || number > 9 || is_number_used(number)) {
        return false;
    }

    // 3. Player 1 (odd) moves when n_moves is even (0, 2, 4, ...),
    //    Player 2 (even) moves when n_moves is odd (1, 3, 5, ...)
    bool odd_turn = (n_moves % 2 == 0);
    if (odd_turn && number % 2 == 0) {
        return false;
    }
    if (!odd_turn && number % 2 == 1) {
        return false;
    }

    board[x][y] = number;
    n_moves++;
    return true;
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == EMPTY) {
        return false;
    }

    board[x][y] = EMPTY;
    n_moves--;
    return true;
}

// Any line of 15 means a win. The player is not needed here:
// the engine calls is_win() right after a move, so the line of 15
// was made by the player who just moved (the game would have
// ended earlier if it existed before).
bool NumericalBoard::is_win(const bgf::Player<int>&) const {
    for (int i = 0; i < 3; i++) {
        // row i
        if (is_line_15(board[i][0], board[i][1], board[i][2])) {
            return true;
        }
        // column i
        if (is_line_15(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }

    // two diagonals
    if (is_line_15(board[0][0], board[1][1], board[2][2])) {
        return true;
    }
    if (is_line_15(board[0][2], board[1][1], board[2][0])) {
        return true;
    }
    return false;
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

// symbol 1 -> odd numbers, symbol 2 -> even numbers.
// Every (empty cell, unused number) pair is one valid move.
std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;

    for (int number = 1; number <= 9; number++) {
        if (number % 2 != symbol % 2) {
            continue;  // wrong parity for this player
        }
        if (is_number_used(number)) {
            continue;
        }

        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < columns; j++) {
                if (board[i][j] == EMPTY) {
                    moves.push_back(bgf::Move<int>(i, j, number));
                }
            }
        }
    }
    return moves;
}

// ==================== NumericalAIPlayer ====================

NumericalAIPlayer::NumericalAIPlayer(std::string name, int symbol)
    : bgf::Player<int>(name, symbol, bgf::PlayerType::AI) {
    max_depth = 3;  // full search is too big (up to 45 moves per turn), so look 3 moves ahead
}

// ai_turn == true  means it is the AI's turn now, so the OPPONENT made the last move.
// ai_turn == false means it is the opponent's turn now, so the AI made the last move.
int NumericalAIPlayer::minimax(bgf::Board<int>& sim_board, int depth, bool ai_turn) const {
    bgf::Player<int> probe(name, symbol, bgf::PlayerType::AI);

    if (sim_board.is_win(probe)) {
        if (ai_turn) {
            return depth - 10;  // opponent won (later loss is better)
        }
        else {
            return 10 - depth;  // AI won (faster win is better)
        }
    }
    if (sim_board.is_draw(probe)) {
        return 0;
    }
    if (depth >= max_depth) {
        return 0;  // stop looking deeper, call it neutral
    }

    int opponent_symbol = 1;
    if (symbol == 1) {
        opponent_symbol = 2;
    }

    if (ai_turn) {
        int best_score = -1000;
        std::vector<bgf::Move<int>> moves = sim_board.get_valid_moves(symbol);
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
        int best_score = 1000;
        std::vector<bgf::Move<int>> moves = sim_board.get_valid_moves(opponent_symbol);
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

std::optional<bgf::Move<int>> NumericalAIPlayer::choose_move() {
    const bgf::Board<int>* board = get_board_ptr();
    if (board == nullptr) {
        return std::nullopt;
    }

    // Work on a private copy so the real board is never changed
    std::unique_ptr<bgf::Board<int>> sim_board = board->clone();
    if (sim_board == nullptr) {
        return std::nullopt;
    }

    std::vector<bgf::Move<int>> candidates = sim_board->get_valid_moves(symbol);
    if (candidates.empty()) {
        return std::nullopt;
    }

    int best_score = -1000;
    int best_index = 0;

    for (int k = 0; k < (int)candidates.size(); k++) {
        sim_board->update_board(candidates[k]);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(candidates[k]);

        if (score > best_score) {
            best_score = score;
            best_index = k;
        }
    }

    return candidates[best_index];
}

// ==================== NumericalConsoleUI ====================

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

std::shared_ptr<bgf::Player<int>> NumericalConsoleUI::create_player(const std::string& label, int symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::RANDOM) {
        return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
    }
    if (type == bgf::PlayerType::AI) {
        return std::make_shared<NumericalAIPlayer>(name, symbol);
    }
    return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<int>>, 2> players;
    players[0] = create_player("Player 1 (odd numbers)", 1);
    players[1] = create_player("Player 2 (even numbers)", 2);
    return players;
}

// The numbers this player can still use (right parity and not on the board yet)
std::vector<int> NumericalConsoleUI::get_available_numbers(const bgf::Player<int>& player) const {
    std::vector<int> numbers;
    const bgf::Board<int>* board = player.get_board_ptr();

    for (int number = 1; number <= 9; number++) {
        if (number % 2 != player.get_symbol() % 2) {
            continue;
        }

        bool used = false;
        if (board != nullptr) {
            for (int i = 0; i < board->get_rows(); i++) {
                for (int j = 0; j < board->get_columns(); j++) {
                    if (board->get_cell(i, j) == number) {
                        used = true;
                    }
                }
            }
        }

        if (!used) {
            numbers.push_back(number);
        }
    }
    return numbers;
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    std::vector<int> available = get_available_numbers(player);

    std::cout << "\n" << player.get_name() << ", your numbers: ";
    for (int k = 0; k < (int)available.size(); k++) {
        std::cout << available[k] << " ";
    }
    std::cout << "\nEnter row, column (0 to 2) and number: ";

    int x, y, number;
    while (true) {
        if (!(std::cin >> x >> y >> number)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Enter three numbers: ";
            continue;
        }
        if (x < 0 || x > 2 || y < 0 || y > 2) {
            std::cout << "Row and column must be between 0 and 2. Try again: ";
            continue;
        }

        bool allowed = false;
        for (int k = 0; k < (int)available.size(); k++) {
            if (available[k] == number) {
                allowed = true;
            }
        }
        if (!allowed) {
            std::cout << "You cannot use " << number << ". Pick one of your numbers: ";
            continue;
        }
        break;
    }

    return bgf::Move<int>(x, y, number);
}

// Same layout as ConsoleUI, but empty cells (0) are shown as blank
void NumericalConsoleUI::display_board_matrix(const std::vector<std::vector<int>>& matrix) const {
    int rows = (int)matrix.size();
    int cols = (int)matrix[0].size();

    std::cout << "\n    ";
    for (int j = 0; j < cols; j++) {
        std::cout << "  " << j << "  ";
    }
    std::cout << "\n   " << std::string(5 * cols, '-') << "\n";

    for (int i = 0; i < rows; i++) {
        std::cout << " " << i << " |";
        for (int j = 0; j < cols; j++) {
            if (matrix[i][j] == 0) {
                std::cout << "    |";
            }
            else {
                std::cout << "  " << matrix[i][j] << " |";
            }
        }
        std::cout << "\n   " << std::string(5 * cols, '-') << "\n";
    }
    std::cout << std::endl;
}
