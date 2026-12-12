
#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// ==================== Misere Tic-Tac-Toe ====================
// Making a line of three means losing the game.

class MisereBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    std::vector<std::pair<int, int>> move_history;

public:
    MisereBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    bool has_line(char symbol) const;
    bool is_full() const;
};

// ==================== Misere AI Player ====================

class MisereAIPlayer : public bgf::Player<char> {
private:
    int minimax(MisereBoard& board, char current, int depth) const;

public:
    MisereAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// ==================== Misere Console UI ====================

class MisereConsoleUI : public bgf::ConsoleUI<char> {
public:
    MisereConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    std::optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char>& player) override;
};
