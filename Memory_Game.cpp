
#include "Memory_Game.h"

#include <iostream>
#include <limits>
#include <string>
#include <utility>

// ==================== MemoryBoard ====================

MemoryBoard::MemoryBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool MemoryBoard::update_board(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int col = move.get_y();
    const char symbol = move.get_symbol();

    // Check the cell position.
    if (!in_bounds(row, col)) {
        return false;
    }

    // The cell must be empty.
    if (board[row][col] != BLANK) {
        return false;
    }

    // The game must not be finished.
    if (n_moves >= 9 || has_any_winning_line()) {
        return false;
    }

    // Only X and O are allowed.
    if (symbol != 'X' && symbol != 'O') {
        return false;
    }

    // Check whose turn it is.
    char expected;

    if (n_moves % 2 == 0) {
        expected = 'X';
    }
    else {
        expected = 'O';
    }

    if (symbol != expected) {
        return false;
    }

    board[row][col] = symbol;
    move_history.emplace_back(row, col);
    ++n_moves;

    return true;
}

bool MemoryBoard::undo_move(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int col = move.get_y();
    const char symbol = move.get_symbol();

    // Check the cell position.
    if (!in_bounds(row, col)) {
        return false;
    }

    // There must be a move to undo.
    if (n_moves == 0) {
        return false;
    }

    // Check the symbol in the cell.
    if (board[row][col] != symbol) {
        return false;
    }

    // Check that the move history is not empty.
    if (move_history.empty()) {
        return false;
    }

    // Only the last move can be undone.
    if (move_history.back() != std::make_pair(row, col)) {
        return false;
    }

    // Check the symbol of the last move.
    char expected_last;

    if ((n_moves - 1) % 2 == 0) {
        expected_last = 'X';
    }
    else {
        expected_last = 'O';
    }

    if (symbol != expected_last) {
        return false;
    }

    board[row][col] = BLANK;
    move_history.pop_back();
    --n_moves;

    return true;
}

bool MemoryBoard::has_winning_line(char symbol) const {
    if (symbol != 'X' && symbol != 'O') {
        return false;
    }

    // Check all rows and columns.
    for (int i = 0; i < 3; ++i) {

        if (board[i][0] == symbol &&
            board[i][1] == symbol &&
            board[i][2] == symbol) {
            return true;
        }

        if (board[0][i] == symbol &&
            board[1][i] == symbol &&
            board[2][i] == symbol) {
            return true;
        }
    }

    // Check the first diagonal.
    if (board[0][0] == symbol &&
        board[1][1] == symbol &&
        board[2][2] == symbol) {
        return true;
    }

    // Check the second diagonal.
    if (board[0][2] == symbol &&
        board[1][1] == symbol &&
        board[2][0] == symbol) {
        return true;
    }

    return false;
}

bool MemoryBoard::has_any_winning_line() const {
    if (has_winning_line('X')) {
        return true;
    }

    if (has_winning_line('O')) {
        return true;
    }

    return false;
}

bool MemoryBoard::is_win(const bgf::Player<char>& player) const {
    return has_winning_line(player.get_symbol());
}

bool MemoryBoard::is_draw(const bgf::Player<char>&) const {
    if (n_moves == 9 && !has_any_winning_line()) {
        return true;
    }

    return false;
}

std::unique_ptr<bgf::Board<char>> MemoryBoard::clone() const {
    return std::make_unique<MemoryBoard>(*this);
}

std::vector<bgf::Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    // Check whether the symbol is valid.
    if (symbol != 'X' && symbol != 'O') {
        return moves;
    }

    // Find the expected symbol for this turn.
    char expected;

    if (n_moves % 2 == 0) {
        expected = 'X';
    }
    else {
        expected = 'O';
    }

    // Check whether this player can make a move.
    if (symbol != expected) {
        return moves;
    }

    if (n_moves >= 9 || has_any_winning_line()) {
        return moves;
    }

    // Add all empty cells as valid moves.
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {

            if (board[row][col] == BLANK) {
                moves.emplace_back(row, col, symbol);
            }
        }
    }

    return moves;
}

std::vector<std::vector<char>> MemoryBoard::get_display_matrix() const {

    // Reveal the board when the game ends.
    if (has_any_winning_line() || n_moves == 9) {
        return board;
    }

    // Hide all marks while the game is running.
    return std::vector<std::vector<char>>(
        rows, std::vector<char>(columns, BLANK)
    );
}


// ==================== MemoryConsoleUI ====================

MemoryConsoleUI::MemoryConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
MemoryConsoleUI::setup_players() {

    auto create_player = [this](
        const std::string& label,
        char symbol
        ) -> std::shared_ptr<bgf::Player<char>> {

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
                return std::make_shared<bgf::RandomPlayer<char>>(
                    name, symbol
                );
            }

            return std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN
            );
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(
    const bgf::Player<char>& player) {

    int row = 0;
    int col = 0;

    std::cout << "\n" << player.get_name();
    std::cout << " (" << player.get_symbol() << ")";
    std::cout << ", enter row and column (0 to 2). ";
    std::cout << "Remember the hidden marks: ";

    while (!(std::cin >> row >> col)) {
        std::cin.clear();

        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n'
        );

        std::cout << "Invalid input. Enter two numbers (0 to 2): ";
    }

    return bgf::Move<char>(row, col, player.get_symbol());
}
