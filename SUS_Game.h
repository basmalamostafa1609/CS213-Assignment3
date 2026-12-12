
#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// ==================== SUS Game ====================
// Players use S and U to form SUS lines.
// The player with the highest score wins.

class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    std::vector<std::vector<int>> placement_order;

    int score_for_symbol_internal(char symbol) const;

public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_score(char symbol) const;
    int score_difference(char symbol) const;
    bool is_full() const;
};

// ==================== SUS AI Player ====================

class SUSAIPlayer : public bgf::Player<char> {
private:
    int minimax(SUSBoard& board, char current, int depth) const;

public:
    SUSAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// ==================== SUS Console UI ====================

class SUSConsoleUI : public bgf::ConsoleUI<char> {
public:
    SUSConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    std::optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char>& player) override;
};
