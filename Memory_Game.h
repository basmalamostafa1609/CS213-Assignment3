
#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

// ==================== Memory Tic-Tac-Toe ====================

class MemoryBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    std::vector<std::pair<int, int>> move_history;

    bool has_winning_line(char symbol) const;
    bool has_any_winning_line() const;

public:
    MemoryBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::vector<std::vector<char>> get_display_matrix() const override;
};

// ==================== Memory Console UI ====================

class MemoryConsoleUI : public bgf::ConsoleUI<char> {
public:
    MemoryConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;

    std::optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char>& player) override;
};
