
#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "Misere_Game.h"
#include "SUS_Game.h"
#include "Numerical_Game.h"
#include "Memory_Game.h"
#include <iostream>
#include <limits>

void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();

    bgf::GameEngine<char> game(board, ui->setup_players(), ui);
    game.run();
}

void play_misere() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();

    bgf::GameEngine<char> game(board, ui->setup_players(), ui);
    game.run();
}

void play_sus() {
    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<SUSBoard>();

    bgf::GameEngine<char> game(board, ui->setup_players(), ui);
    game.run();

    std::cout << "Final SUS score - S: " << board->get_score('S')
        << ", U: " << board->get_score('U') << "\n";
}

void play_numerical() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();

    bgf::GameEngine<int> game(board, ui->setup_players(), ui);
    game.run();
}

void play_memory() {
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();

    std::cout << "\nMemory Tic-Tac-Toe: marks are hidden after each move.\n"
        << "Remember their positions; the board is revealed at the end.\n";

    bgf::GameEngine<char> game(board, ui->setup_players(), ui);
    game.run();
}

int main() {
    int choice;

    while (true) {
        std::cout << "\n========================================\n"
            << "         FCAI BOARD GAMES SUITE\n"
            << "========================================\n"
            << "1. Classic X-O (reference game)\n"
            << "2. Misère Tic Tac Toe (#5)\n"
            << "3. SUS (#1)\n"
            << "4. Numerical Tic-Tac-Toe (#9)\n"
            << "5. Memory Tic-Tac-Toe (#13)\n"
            << "0. Exit\n"
            << "Choose a game: ";

        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Please enter a number.\n";
            continue;
        }

        if (choice == 0) {
            break;
        }

        switch (choice) {
        case 1:
            play_xo();
            break;

        case 2:
            play_misere();
            break;

        case 3:
            play_sus();
            break;

        case 4:
            play_numerical();
            break;

        case 5:
            play_memory();
            break;

        default:
            std::cout << "Invalid choice. Try again.\n";
        }
    }

    return 0;
}
