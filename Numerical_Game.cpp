
#include "Numerical_Game.h"

#include <iostream>
#include <limits>
#include <utility>

// ==================== NumericalBoard ====================

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, BLANK) {
}

bool NumericalBoard::number_used(int number) const {
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {
            if (board[row][col] == number) {
                return true;
            }
        }
    }

    return false;
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    const int row = move.get_x();
    const int col = move.get_y();
    const int number = move.get_symbol();

    // Check the position.
    if (!in_bounds(row, col)) {
        return false;
    }

    // The cell must be empty.
    if (board[row][col] != BLANK) {
        return false;
    }

    // The game must not be finished.
    if (n_moves >= 9 || has_15_line()) {
        return false;
    }

    // Only numbers from 1 to 9 are allowed.
    if (number < 1 || number > 9) {
        return false;
    }

    // A number cannot be used more than once.
    if (number_used(number)) {
        return false;
    }

    // Player 1 uses odd numbers. Player 2 uses even numbers.
    const bool odd_turn = (n_moves % 2 == 0);

    if (odd_turn && number % 2 == 0) {
        return false;
    }

    if (!odd_turn && number % 2 != 0) {
        return false;
    }

    board[row][col] = number;
    move_history.emplace_back(row, col);
    ++n_moves;

    return true;
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    const int row = move.get_x();
    const int col = move.get_y();
    const int number = move.get_symbol();

    // Check the position.
    if (!in_bounds(row, col)) {
        return false;
    }

    // The cell must contain the given number.
    if (board[row][col] != number || number == BLANK) {
        return false;
    }

    // There must be a previous move.
    if (move_history.empty()) {
        return false;
    }

    // Only the last move can be undone.
    if (move_history.back() != std::make_pair(row, col)) {
        return false;
    }

    board[row][col] = BLANK;
    move_history.pop_back();
    --n_moves;

    return true;
}

bool NumericalBoard::has_15_line() const {
    auto line_is_15 = [](int a, int b, int c) {
        if (a == BLANK || b == BLANK || c == BLANK) {
            return false;
        }

        return a + b + c == 15;
        };

    // Check all rows and columns.
    for (int i = 0; i < 3; ++i) {
        if (line_is_15(board[i][0], board[i][1], board[i][2])) {
            return true;
        }

        if (line_is_15(board[0][i], board[1][i], board[2][i])) {
            return true;
        }
    }

    // Check the first diagonal.
    if (line_is_15(board[0][0], board[1][1], board[2][2])) {
        return true;
    }

    // Check the second diagonal.
    if (line_is_15(board[0][2], board[1][1], board[2][0])) {
        return true;
    }

    return false;
}

bool NumericalBoard::is_win(const bgf::Player<int>&) const {
    return has_15_line();
}

bool NumericalBoard::is_draw(const bgf::Player<int>&) const {
    if (n_moves == 9 && !has_15_line()) {
        return true;
    }

    return false;
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(
    int player_parity) const {

    std::vector<bgf::Move<int>> moves;

    // Only player 1 or player 2 is allowed.
    if (player_parity != 1 && player_parity != 2) {
        return moves;
    }

    // No moves are allowed after the game ends.
    if (n_moves >= 9 || has_15_line()) {
        return moves;
    }

    // Player 1 uses odd numbers. Player 2 uses even numbers.
    const bool odd_player = (player_parity == 1);
    const bool odd_turn = (n_moves % 2 == 0);

    // Check whether it is this player's turn.
    if (odd_player != odd_turn) {
        return moves;
    }

    // Try every number from 1 to 9.
    for (int number = 1; number <= 9; ++number) {

        // Skip numbers that do not belong to this player.
        if ((number % 2 == 1) != odd_player) {
            continue;
        }

        // Skip numbers that have already been used.
        if (number_used(number)) {
            continue;
        }

        // Try every empty cell with this number.
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < columns; ++col) {

                if (board[row][col] == BLANK) {
                    moves.emplace_back(row, col, number);
                }
            }
        }
    }

    return moves;
}


// ==================== NumericalConsoleUI ====================

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

std::array<std::shared_ptr<bgf::Player<int>>, 2>
NumericalConsoleUI::setup_players() {

    auto create_player = [this](
        const std::string& label,
        int parity_symbol
        ) -> std::shared_ptr<bgf::Player<int>> {

            const std::string name = prompt_player_name(label);
            int choice = 1;

            std::cout << "Choose " << label << " type:\n";
            std::cout << "1. Human\n";
            std::cout << "2. Random Computer\n";
            std::cout << "> ";

            while (!(std::cin >> choice) || choice < 1 || choice > 2) {
                std::cin.clear();
                std::cin.ignore(
                    std::numeric_limits<std::streamsize>::max(), '\n'
                );

                std::cout << "Invalid choice. Enter 1 or 2: ";
            }

            if (choice == 2) {
                return std::make_shared<bgf::RandomPlayer<int>>(
                    name, parity_symbol
                );
            }

            return std::make_shared<bgf::Player<int>>(
                name, parity_symbol, bgf::PlayerType::HUMAN
            );
        };

    return {
        create_player("Player 1 (Odd numbers)", 1),
        create_player("Player 2 (Even numbers)", 2)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(
    const bgf::Player<int>& player) {

    int row = 0;
    int col = 0;
    int number = 0;

    const bool odd_player = (player.get_symbol() == 1);

    std::cout << "\n" << player.get_name();

    if (odd_player) {
        std::cout << " (Odd: 1, 3, 5, 7, 9)";
    }
    else {
        std::cout << " (Even: 2, 4, 6, 8)";
    }

    std::cout << ", enter row, column and number (0-2, 0-2, 1-9): ";

    while (!(std::cin >> row >> col >> number)) {
        std::cin.clear();
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n'
        );

        std::cout << "Invalid input. Enter three numbers: ";
    }

    return bgf::Move<int>(row, col, number);
}
