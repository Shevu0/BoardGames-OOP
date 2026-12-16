#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "Numerical_Game.h"
#include "Memory_Game.h"
#include "SUS_Game.h"
#include "Misere_Game.h"
#include "Diamond_Game.h"
#include "FourInARow_Game.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"
#include "FiveByFive_Game.h"
#include "Word_Game.h"
#include "Infinity_Game.h"
#include <iostream>

void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_numerical() {
    std::shared_ptr<NumericalConsoleUI> ui = std::make_shared<NumericalConsoleUI>();
    std::shared_ptr<NumericalBoard> board = std::make_shared<NumericalBoard>();
    std::array<std::shared_ptr<bgf::Player<int>>, 2> players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_memory() {
    std::shared_ptr<XOConsoleUI> ui = std::make_shared<XOConsoleUI>();
    std::shared_ptr<MemoryBoard> board = std::make_shared<MemoryBoard>();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

    // Game over: show the real board
    ui->display_message("The real board was:");
    ui->display_board_matrix(board->get_board_matrix());
}

void play_sus() {
    std::shared_ptr<SUSConsoleUI> ui = std::make_shared<SUSConsoleUI>();
    std::shared_ptr<SUSBoard> board = std::make_shared<SUSBoard>();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

    // Game over: show the points of each player
    std::cout << players[0]->get_name() << " (S): " << board->get_score('S') << " points\n";
    std::cout << players[1]->get_name() << " (U): " << board->get_score('U') << " points\n";
}

void play_misere() {
    std::shared_ptr<MisereConsoleUI> ui = std::make_shared<MisereConsoleUI>();
    std::shared_ptr<MisereBoard> board = std::make_shared<MisereBoard>();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_diamond() {
    std::shared_ptr<DiamondConsoleUI> ui = std::make_shared<DiamondConsoleUI>();
    std::shared_ptr<DiamondBoard> board = std::make_shared<DiamondBoard>();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_four_in_a_row() {
    std::shared_ptr<FourInARowConsoleUI> ui = std::make_shared<FourInARowConsoleUI>();
    std::shared_ptr<FourInARowBoard> board = std::make_shared<FourInARowBoard>();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_four_by_four() {
    std::shared_ptr<FourByFourConsoleUI> ui = std::make_shared<FourByFourConsoleUI>();
    std::shared_ptr<FourByFourBoard> board = std::make_shared<FourByFourBoard>();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_pyramid() {
    std::shared_ptr<PyramidConsoleUI> ui = std::make_shared<PyramidConsoleUI>();
    std::shared_ptr<PyramidBoard> board = std::make_shared<PyramidBoard>();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_five_by_five() {
    std::shared_ptr<FiveByFiveConsoleUI> ui = std::make_shared<FiveByFiveConsoleUI>();
    std::shared_ptr<FiveByFiveBoard> board = std::make_shared<FiveByFiveBoard>();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

    // Game over: show the three-in-a-row count of each player
    std::cout << players[0]->get_name() << " (X): " << board->count_three_in_a_row('X') << " three-in-a-row\n";
    std::cout << players[1]->get_name() << " (O): " << board->count_three_in_a_row('O') << " three-in-a-row\n";
}

void play_word() {
    std::shared_ptr<WordConsoleUI> ui = std::make_shared<WordConsoleUI>();
    std::shared_ptr<WordBoard> board = std::make_shared<WordBoard>();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_infinity() {
    std::shared_ptr<InfinityConsoleUI> ui = std::make_shared<InfinityConsoleUI>();
    std::shared_ptr<InfinityBoard> board = std::make_shared<InfinityBoard>();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Classic X-O (3x3)\n"
            << "2. Numerical Tic-Tac-Toe\n"
            << "3. Memory Tic-Tac-Toe\n"
            << "4. SUS\n"
            << "5. Misere Tic-Tac-Toe\n"
            << "6. Diamond Tic-Tac-Toe\n"
            << "7. Four-in-a-row\n"
            << "8. 4x4 Tic-Tac-Toe\n"
            << "9. Pyramid Tic-Tac-Toe\n"
            << "10. 5x5 Tic-Tac-Toe\n"
            << "11. Word Tic-Tac-Toe\n"
            << "12. Infinity Tic-Tac-Toe\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_xo();
            break;
        case 2:
            play_numerical();
            break;
        case 3:
            play_memory();
            break;
        case 4:
            play_sus();
            break;
        case 5:
            play_misere();
            break;
        case 6:
            play_diamond();
            break;
        case 7:
            play_four_in_a_row();
            break;
        case 8:
            play_four_by_four();
            break;
        case 9:
            play_pyramid();
            break;
        case 10:
            play_five_by_five();
            break;
        case 11:
            play_word();
            break;
        case 12:
            play_infinity();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}