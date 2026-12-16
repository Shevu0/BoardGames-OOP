#include "Infinity_Game.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>
#include <random>

// =====================================================================
//                              InfinityBoard
// =====================================================================

InfinityBoard::InfinityBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

// Place a mark in an empty square. If the board now has more than 6
// marks, the oldest one disappears.
bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y)) return false;
    if (board[x][y] != BLANK) return false;

    board[x][y] = move.get_symbol();
    history.push_back({ x, y });
    n_moves++;

    if ((int)history.size() > MAX_MARKS) {
        std::pair<int, int> oldest = history.front();
        history.pop_front();

        // Remember what vanished so undo_move() can bring it back
        vanished.push_back(bgf::Move<char>(oldest.first, oldest.second, board[oldest.first][oldest.second]));
        board[oldest.first][oldest.second] = BLANK;
    }
    else {
        vanished.push_back(std::nullopt);
    }
    return true;
}

// Take back the LAST move (the AI always undoes in reverse order).
bool InfinityBoard::undo_move(const bgf::Move<char>& move) {
    if (history.empty() || vanished.empty()) return false;

    int x = move.get_x();
    int y = move.get_y();
    if (history.back() != std::make_pair(x, y)) return false;

    board[x][y] = BLANK;
    history.pop_back();
    n_moves--;

    // Put back the mark that this move made disappear
    std::optional<bgf::Move<char>> old = vanished.back();
    vanished.pop_back();
    if (old) {
        board[old->get_x()][old->get_y()] = old->get_symbol();
        history.push_front({ old->get_x(), old->get_y() });
    }
    return true;
}

// Three in a row (after the oldest mark has already vanished).
bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; i++) {
        // Row i or column i
        if (board[i][0] == s && board[i][1] == s && board[i][2] == s) return true;
        if (board[0][i] == s && board[1][i] == s && board[2][i] == s) return true;
    }
    // Diagonals
    if (board[0][0] == s && board[1][1] == s && board[2][2] == s) return true;
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;

    return false;
}

// Marks keep vanishing, so the board never fills up: no draws.
bool InfinityBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    return false;
}

std::unique_ptr<bgf::Board<char>> InfinityBoard::clone() const {
    return std::make_unique<InfinityBoard>(*this);
}

std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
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

// When the board is full of marks (6), the oldest one vanishes on the
// next move: show it in lower case as a warning.
std::vector<std::vector<char>> InfinityBoard::get_display_matrix() const {
    std::vector<std::vector<char>> display = board;

    if ((int)history.size() == MAX_MARKS) {
        std::pair<int, int> oldest = history.front();
        char& cell = display[oldest.first][oldest.second];
        cell = static_cast<char>(std::tolower(static_cast<unsigned char>(cell)));
    }
    return display;
}

// =====================================================================
//                            InfinityAIPlayer
// =====================================================================

InfinityAIPlayer::InfinityAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char InfinityAIPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

// Minimax with alpha-beta pruning.
// Positive = good for the AI. Winning sooner / losing later scores better.
int InfinityAIPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> me(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    // Only the player who just moved can have made a line
    if (!is_maximizing && sim_board.is_win(me)) return 100 - depth;
    if (is_maximizing && sim_board.is_win(opponent)) return depth - 100;

    // Looked far enough: nobody wins in sight
    if (depth >= SEARCH_DEPTH) return 0;

    char turn_symbol = is_maximizing ? symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(turn_symbol);

    int best = is_maximizing ? -1000 : 1000;
    for (const bgf::Move<char>& m : moves) {
        sim_board.update_board(m);
        int score = minimax(sim_board, depth + 1, alpha, beta, !is_maximizing);
        sim_board.undo_move(m);

        if (is_maximizing) {
            best = std::max(best, score);
            alpha = std::max(alpha, best);
        }
        else {
            best = std::min(best, score);
            beta = std::min(beta, best);
        }
        if (alpha >= beta) break;   // the other player will never allow this line
    }
    return best;
}

std::optional<bgf::Move<char>> InfinityAIPlayer::choose_move() {
    const bgf::Board<char>* real_board = get_board_ptr();
    if (real_board == nullptr) return std::nullopt;

    // Work on a copy so the real board is never touched
    std::unique_ptr<bgf::Board<char>> sim_board = real_board->clone();

    std::vector<bgf::Move<char>> moves = sim_board->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    // Shuffle so equally good moves are picked at random (more varied games)
    static std::mt19937 rng{ std::random_device{}() };
    std::shuffle(moves.begin(), moves.end(), rng);

    int best_score = -1000;
    int best_index = 0;

    for (int k = 0; k < (int)moves.size(); k++) {
        sim_board->update_board(moves[k]);
        int score = minimax(*sim_board, 1, -1000, 1000, false);
        sim_board->undo_move(moves[k]);

        if (score > best_score) {
            best_score = score;
            best_index = k;
        }
    }
    return moves[best_index];
}

// =====================================================================
//                          InfinityConsoleUI
// =====================================================================

InfinityConsoleUI::InfinityConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// Ask for both players' names and types, then create them.
std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    display_message("Infinity Tic-Tac-Toe: at most 6 marks stay on the board.\n"
        "A lower-case mark (x / o) is the oldest one - it vanishes after the next move.");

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
            players[i] = std::make_shared<InfinityAIPlayer>(name, symbols[i]);
        }
        else {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        }
    }
    return players;
}

std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0-2): ";

    while (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Please enter two numbers: ";
    }

    // The board checks the square; if it is invalid the engine asks again.
    return bgf::Move<char>(x, y, player.get_symbol());
}
