#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// Player 1 uses odd numbers: 1, 3, 5, 7, 9.
// Player 2 uses even numbers: 2, 4, 6, 8.
// A player wins by completing a row, column, or diagonal
// whose sum is 15.

class NumericalBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;

    std::vector<std::pair<int, int>> move_history;

    bool number_used(int number) const;
    bool has_15_line() const;

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool undo_move(const bgf::Move<int>& move) override;

    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::unique_ptr<bgf::Board<int>> clone() const override;

    std::vector<bgf::Move<int>> get_valid_moves(
        int player_parity) const override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI();

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;

    std::optional<bgf::Move<int>> get_human_move(
        const bgf::Player<int>& player) override;
};
