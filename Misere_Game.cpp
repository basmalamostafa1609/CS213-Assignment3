
#include "Misere_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

namespace {

    char other_mark(char symbol) {
        return symbol == 'X' ? 'O' : 'X';
    }

    std::shared_ptr<bgf::Player<char>> make_misere_player(
        const std::string& name, char symbol, bgf::PlayerType type) {

        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }

        if (type == bgf::PlayerType::AI) {
            return std::make_shared<MisereAIPlayer>(name, symbol);
        }

        return std::make_shared<bgf::Player<char>>(
            name, symbol, bgf::PlayerType::HUMAN);
    }

}

// ==================== Misere Tic-Tac-Toe ====================

// Board

MisereBoard::MisereBoard() : bgf::Board<char>(3, 3, BLANK) {
}

bool MisereBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x();
    int col = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(row, col) || board[row][col] != BLANK) {
        return false;
    }

    if (symbol != 'X' && symbol != 'O') {
        return false;
    }

    if (is_full() || has_line('X') || has_line('O')) {
        return false;
    }

    if (n_moves % 2 == 0 && symbol != 'X') {
        return false;
    }

    if (n_moves % 2 == 1 && symbol != 'O') {
        return false;
    }

    board[row][col] = symbol;
    move_history.emplace_back(row, col);
    ++n_moves;

    return true;
}

bool MisereBoard::undo_move(const bgf::Move<char>& move) {
    int row = move.get_x();
    int col = move.get_y();

    if (!in_bounds(row, col) || n_moves == 0) {
        return false;
    }

    if (board[row][col] != move.get_symbol()) {
        return false;
    }

    if (move_history.empty()) {
        return false;
    }

    if (move_history.back() != std::make_pair(row, col)) {
        return false;
    }

    char expected_last = ((n_moves - 1) % 2 == 0) ? 'X' : 'O';

    if (move.get_symbol() != expected_last) {
        return false;
    }

    board[row][col] = BLANK;
    move_history.pop_back();
    --n_moves;

    return true;
}

bool MisereBoard::has_line(char symbol) const {
    if (symbol != 'X' && symbol != 'O') {
        return false;
    }

    for (int i = 0; i < 3; ++i) {
        // Check rows
        if (board[i][0] == symbol &&
            board[i][1] == symbol &&
            board[i][2] == symbol) {
            return true;
        }

        // Check columns
        if (board[0][i] == symbol &&
            board[1][i] == symbol &&
            board[2][i] == symbol) {
            return true;
        }
    }

    // Check diagonals
    if (board[0][0] == symbol &&
        board[1][1] == symbol &&
        board[2][2] == symbol) {
        return true;
    }

    if (board[0][2] == symbol &&
        board[1][1] == symbol &&
        board[2][0] == symbol) {
        return true;
    }

    return false;
}

bool MisereBoard::is_full() const {
    return n_moves >= 9;
}

bool MisereBoard::is_win(const bgf::Player<char>&) const {
    return false;
}

bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    return has_line(player.get_symbol());
}

bool MisereBoard::is_draw(const bgf::Player<char>&) const {
    return is_full() && !has_line('X') && !has_line('O');
}

std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
    return std::make_unique<MisereBoard>(*this);
}

std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    if (symbol != 'X' && symbol != 'O') {
        return moves;
    }

    if (is_full() || has_line('X') || has_line('O')) {
        return moves;
    }

    if (n_moves % 2 == 0 && symbol != 'X') {
        return moves;
    }

    if (n_moves % 2 == 1 && symbol != 'O') {
        return moves;
    }

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {
            if (board[row][col] == BLANK) {
                moves.emplace_back(row, col, symbol);
            }
        }
    }

    return moves;
}

// AI Player

MisereAIPlayer::MisereAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

int MisereAIPlayer::minimax(MisereBoard& sim, char current, int depth) const {
    char opponent = other_mark(this->symbol);

    if (sim.has_line(this->symbol)) {
        return -10 + depth;
    }

    if (sim.has_line(opponent)) {
        return 10 - depth;
    }

    if (sim.is_full()) {
        return 0;
    }

    bool maximizing = (current == this->symbol);

    int best;

    if (maximizing) {
        best = std::numeric_limits<int>::min();
    }
    else {
        best = std::numeric_limits<int>::max();
    }

    for (const auto& move : sim.get_valid_moves(current)) {
        if (!sim.update_board(move)) {
            continue;
        }

        int score = minimax(sim, other_mark(current), depth + 1);

        sim.undo_move(move);

        if (maximizing) {
            best = std::max(best, score);
        }
        else {
            best = std::min(best, score);
        }
    }

    return best;
}

std::optional<bgf::Move<char>> MisereAIPlayer::choose_move() {
    const auto* source =
        dynamic_cast<const MisereBoard*>(this->get_board_ptr());

    if (source == nullptr) {
        return std::nullopt;
    }

    MisereBoard sim = *source;

    auto moves = sim.get_valid_moves(this->symbol);

    if (moves.empty()) {
        return std::nullopt;
    }

    int best = std::numeric_limits<int>::min();

    std::optional<bgf::Move<char>> choice;

    for (const auto& move : moves) {
        if (!sim.update_board(move)) {
            continue;
        }

        int score = minimax(sim, other_mark(this->symbol), 1);

        sim.undo_move(move);

        if (!choice || score > best) {
            best = score;
            choice = move;
        }
    }

    return choice;
}

// Console UI

MisereConsoleUI::MisereConsoleUI() : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
MisereConsoleUI::setup_players() {

    auto create_player = [this](const std::string& label, char symbol) {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        return make_misere_player(name, symbol, type);
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>>
MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {

    int row, col;

    std::cout << "\n" << player.get_name()
        << " (" << player.get_symbol()
        << "), enter row and column (0-2): ";

    if (!(std::cin >> row >> col)) {
        std::cin.clear();
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n');

        return std::nullopt;
    }

    return bgf::Move<char>(row, col, player.get_symbol());
}
