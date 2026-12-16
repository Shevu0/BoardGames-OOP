#include "FiveByFive_Game.h"
#include <iostream>
#include <limits>

// =====================================================================
//                            FiveByFiveBoard
// =====================================================================

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}

// Count the lines of 3 squares that hold exactly `wanted` copies of
// `symbol` and fill the rest with blanks.
// We start a line at every square and walk 3 steps in 4 directions:
// right, down, down-right and down-left. (The other 4 directions would
// count the same lines again.)
static int count_lines(const std::vector<std::vector<char>>& board, char symbol, int wanted, char blank) {
    int directions[4][2] = {
        { 0,  1 },   // horizontal
        { 1,  0 },   // vertical
        { 1,  1 },   // diagonal down-right
        { 1, -1 }    // diagonal down-left
    };
    int size = static_cast<int>(board.size());

    int count = 0;
    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            for (int d = 0; d < 4; d++) {
                int end_r = r + 2 * directions[d][0];
                int end_c = c + 2 * directions[d][1];

                // The end of the line must still be on the board
                if (end_r < 0 || end_r >= size || end_c < 0 || end_c >= size) continue;

                int mine = 0, blanks = 0;
                for (int step = 0; step < 3; step++) {
                    char cell = board[r + step * directions[d][0]][c + step * directions[d][1]];
                    if (cell == symbol) mine++;
                    else if (cell == blank) blanks++;
                }
                if (mine == wanted && mine + blanks == 3) count++;
            }
        }
    }
    return count;
}

int FiveByFiveBoard::count_three_in_a_row(char symbol) const {
    return count_lines(board, symbol, 3, BLANK);
}

int FiveByFiveBoard::count_open_twos(char symbol) const {
    return count_lines(board, symbol, 2, BLANK);
}

// Place X or O in an empty square (only while the game is not finished).
bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (is_finished()) return false;
    if (!in_bounds(x, y)) return false;
    if (board[x][y] != BLANK) return false;

    board[x][y] = move.get_symbol();
    n_moves++;
    return true;
}

// Remove a symbol (used by the AI to "take back" a move).
bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    n_moves--;
    return true;
}

// The result is only decided after all 24 moves.
// The engine asks about the player who just moved, so we need both
// is_win (they have more) and is_lose (the opponent has more).
bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (!is_finished()) return false;
    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';
    return count_three_in_a_row(me) > count_three_in_a_row(opp);
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (!is_finished()) return false;
    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';
    return count_three_in_a_row(me) < count_three_in_a_row(opp);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (!is_finished()) return false;
    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';
    return count_three_in_a_row(me) == count_three_in_a_row(opp);
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

// Every empty square is a valid move (none once the game is finished).
std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (is_finished()) return moves;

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
//                          FiveByFiveAIPlayer
// =====================================================================

FiveByFiveAIPlayer::FiveByFiveAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char FiveByFiveAIPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

// Positive = good for the AI, negative = good for the opponent.
int FiveByFiveAIPlayer::evaluate(const FiveByFiveBoard& board) const {
    char opp = opponent_symbol();
    int sequences = board.count_three_in_a_row(symbol) - board.count_three_in_a_row(opp);
    int open_twos = board.count_open_twos(symbol) - board.count_open_twos(opp);
    return 10 * sequences + open_twos;
}

// Minimax with alpha-beta pruning, stopping after `depth` reaches 0.
int FiveByFiveAIPlayer::minimax(FiveByFiveBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    if (depth == 0 || sim_board.is_finished()) {
        // A finished game: only the real result matters, and it beats any guess
        if (sim_board.is_finished()) {
            return 1000 * (sim_board.count_three_in_a_row(symbol)
                - sim_board.count_three_in_a_row(opponent_symbol()));
        }
        return evaluate(sim_board);
    }

    char turn_symbol = is_maximizing ? symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(turn_symbol);

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const bgf::Move<char>& m : moves) {
            sim_board.update_board(m);
            int score = minimax(sim_board, depth - 1, alpha, beta, false);
            sim_board.undo_move(m);

            if (score > best) best = score;
            if (best > alpha) alpha = best;
            if (alpha >= beta) break;   // opponent will never allow this line
        }
        return best;
    }
    else {
        int best = std::numeric_limits<int>::max();
        for (const bgf::Move<char>& m : moves) {
            sim_board.update_board(m);
            int score = minimax(sim_board, depth - 1, alpha, beta, true);
            sim_board.undo_move(m);

            if (score < best) best = score;
            if (best < beta) beta = best;
            if (alpha >= beta) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FiveByFiveAIPlayer::choose_move() {
    const FiveByFiveBoard* real_board = dynamic_cast<const FiveByFiveBoard*>(get_board_ptr());
    if (real_board == nullptr) return std::nullopt;

    // Work on a copy so the real board is never touched
    FiveByFiveBoard sim_board = *real_board;

    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    int best_index = 0;

    for (int k = 0; k < (int)moves.size(); k++) {
        sim_board.update_board(moves[k]);
        int score = minimax(sim_board, SEARCH_DEPTH - 1,
            std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        sim_board.undo_move(moves[k]);

        if (score > best_score) {
            best_score = score;
            best_index = k;
        }
    }
    return moves[best_index];
}

// =====================================================================
//                          FiveByFiveConsoleUI
// =====================================================================

FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

// Ask for both players' names and types, then create them.
std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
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
            players[i] = std::make_shared<FiveByFiveAIPlayer>(name, symbols[i]);
        }
        else {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        }
    }
    return players;
}

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;

    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0-4): ";

    while (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Please enter two numbers: ";
    }

    // The board checks the square; if it is invalid the engine asks again.
    return bgf::Move<char>(x, y, player.get_symbol());
}
