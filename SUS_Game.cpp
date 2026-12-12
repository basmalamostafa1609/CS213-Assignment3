
#include "SUS_Game.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

// ==================== Helper Function ====================

namespace {

    std::shared_ptr<bgf::Player<char>> make_sus_player(
        const std::string& name,
        char symbol,
        bgf::PlayerType type) {

        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }

        if (type == bgf::PlayerType::AI) {
            return std::make_shared<SUSAIPlayer>(name, symbol);
        }

        return std::make_shared<bgf::Player<char>>(
            name, symbol, bgf::PlayerType::HUMAN
        );
    }

}


// ==================== SUSBoard ====================

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK),
    placement_order(3, std::vector<int>(3, -1)) {
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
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

    // The board must not be full.
    if (is_full()) {
        return false;
    }

    // Only S and U are allowed.
    if (symbol != 'S' && symbol != 'U') {
        return false;
    }

    // Player 1 must use S.
    if (n_moves % 2 == 0 && symbol != 'S') {
        return false;
    }

    // Player 2 must use U.
    if (n_moves % 2 == 1 && symbol != 'U') {
        return false;
    }

    board[row][col] = symbol;

    // Save the order in which this cell was filled.
    placement_order[row][col] = n_moves;

    ++n_moves;

    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int col = move.get_y();

    // Check the cell position.
    if (!in_bounds(row, col)) {
        return false;
    }

    // The cell must contain the given symbol.
    if (board[row][col] != move.get_symbol()) {
        return false;
    }

    // There must be a move to undo.
    if (n_moves == 0) {
        return false;
    }

    // Only the most recent move can be undone.
    if (placement_order[row][col] != n_moves - 1) {
        return false;
    }

    board[row][col] = BLANK;
    placement_order[row][col] = -1;

    --n_moves;

    return true;
}

int SUSBoard::score_for_symbol_internal(char symbol) const {

    // The eight possible lines on the board.
    static const int lines[8][3][2] = {
        {{0, 0}, {0, 1}, {0, 2}},
        {{1, 0}, {1, 1}, {1, 2}},
        {{2, 0}, {2, 1}, {2, 2}},

        {{0, 0}, {1, 0}, {2, 0}},
        {{0, 1}, {1, 1}, {2, 1}},
        {{0, 2}, {1, 2}, {2, 2}},

        {{0, 0}, {1, 1}, {2, 2}},
        {{0, 2}, {1, 1}, {2, 0}}
    };

    int score = 0;

    for (const auto& line : lines) {

        const int row0 = line[0][0];
        const int col0 = line[0][1];

        const int row1 = line[1][0];
        const int col1 = line[1][1];

        const int row2 = line[2][0];
        const int col2 = line[2][1];

        // Check whether the line forms SUS.
        if (board[row0][col0] != 'S') {
            continue;
        }

        if (board[row1][col1] != 'U') {
            continue;
        }

        if (board[row2][col2] != 'S') {
            continue;
        }

        // Find the most recently placed letter.
        const int latest = std::max({
            placement_order[row0][col0],
            placement_order[row1][col1],
            placement_order[row2][col2]
            });

        char owner = ' ';

        if (placement_order[row0][col0] == latest) {
            owner = board[row0][col0];
        }

        if (placement_order[row1][col1] == latest) {
            owner = board[row1][col1];
        }

        if (placement_order[row2][col2] == latest) {
            owner = board[row2][col2];
        }

        // Give the point to the player who completed SUS.
        if (owner == symbol) {
            ++score;
        }
    }

    return score;
}

int SUSBoard::get_score(char symbol) const {
    if (symbol != 'S' && symbol != 'U') {
        return 0;
    }

    return score_for_symbol_internal(symbol);
}

int SUSBoard::score_difference(char symbol) const {

    if (symbol == 'S') {
        return get_score('S') - get_score('U');
    }

    if (symbol == 'U') {
        return get_score('U') - get_score('S');
    }

    return 0;
}

bool SUSBoard::is_full() const {
    return n_moves >= 9;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (!is_full()) {
        return false;
    }

    return score_difference(player.get_symbol()) > 0;
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (!is_full()) {
        return false;
    }

    return score_difference(player.get_symbol()) < 0;
}

bool SUSBoard::is_draw(const bgf::Player<char>&) const {
    if (!is_full()) {
        return false;
    }

    return score_difference('S') == 0;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {

    std::vector<bgf::Move<char>> moves;

    // The board must not be full.
    if (is_full()) {
        return moves;
    }

    // Only S and U are allowed.
    if (symbol != 'S' && symbol != 'U') {
        return moves;
    }

    // Check whether it is the correct player's turn.
    if (n_moves % 2 == 0 && symbol != 'S') {
        return moves;
    }

    if (n_moves % 2 == 1 && symbol != 'U') {
        return moves;
    }

    // Add every empty cell as a possible move.
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {

            if (board[row][col] == BLANK) {
                moves.emplace_back(row, col, symbol);
            }
        }
    }

    return moves;
}


// ==================== SUSAIPlayer ====================

SUSAIPlayer::SUSAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(
        std::move(name), symbol, bgf::PlayerType::AI) {
}

int SUSAIPlayer::minimax(SUSBoard& sim, char current, int depth) const {

    // Stop when the board is full.
    if (sim.is_full()) {
        return sim.score_difference(this->symbol) * 100;
    }

    // Check whether the AI is playing this turn.
    const bool maximizing = (current == this->symbol);

    int best;

    if (maximizing) {
        best = std::numeric_limits<int>::min();
    }
    else {
        best = std::numeric_limits<int>::max();
    }

    // Try all valid moves.
    for (const auto& move : sim.get_valid_moves(current)) {

        if (!sim.update_board(move)) {
            continue;
        }

        // Change to the other player's turn.
        char next;

        if (current == 'S') {
            next = 'U';
        }
        else {
            next = 'S';
        }

        const int score = minimax(sim, next, depth + 1);

        // Undo the move before trying another one.
        sim.undo_move(move);

        if (maximizing) {
            best = std::max(best, score);
        }
        else {
            best = std::min(best, score);
        }
    }

    // Return zero if no valid move was found.
    if (best == std::numeric_limits<int>::min()) {
        return 0;
    }

    if (best == std::numeric_limits<int>::max()) {
        return 0;
    }

    return best;
}

std::optional<bgf::Move<char>> SUSAIPlayer::choose_move() {

    // Get the current game board.
    const auto* source =
        dynamic_cast<const SUSBoard*>(this->get_board_ptr());

    if (!source) {
        return std::nullopt;
    }

    // Create a copy to test possible moves.
    SUSBoard sim = *source;

    const auto moves = sim.get_valid_moves(this->symbol);

    if (moves.empty()) {
        return std::nullopt;
    }

    int best = std::numeric_limits<int>::min();

    std::optional<bgf::Move<char>> choice;

    // Find the other player's symbol.
    char next;

    if (this->symbol == 'S') {
        next = 'U';
    }
    else {
        next = 'S';
    }

    // Test every possible move.
    for (const auto& move : moves) {

        if (!sim.update_board(move)) {
            continue;
        }

        const int score = minimax(sim, next, 1);

        // Undo the move before testing the next one.
        sim.undo_move(move);

        // Keep the move with the highest score.
        if (!choice || score > best) {
            best = score;
            choice = move;
        }
    }

    return choice;
}


// ==================== SUSConsoleUI ====================

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
SUSConsoleUI::setup_players() {

    auto create = [this](
        const std::string& label,
        char symbol) {

            const auto name = prompt_player_name(label);
            const auto type = prompt_player_type(label);

            return make_sus_player(name, symbol, type);
        };

    std::cout << "\nSUS symbols are fixed: ";
    std::cout << "Player 1 uses S, Player 2 uses U.\n";

    return {
        create("Player 1 (S)", 'S'),
        create("Player 2 (U)", 'U')
    };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(
    const bgf::Player<char>& player) {

    int row = -1;
    int col = -1;

    std::cout << "\n" << player.get_name();
    std::cout << " (" << player.get_symbol() << ")";
    std::cout << ", enter row and column (0-2): ";

    if (!(std::cin >> row >> col)) {
        std::cin.clear();

        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n'
        );

        return std::nullopt;
    }

    return bgf::Move<char>(row, col, player.get_symbol());
}
