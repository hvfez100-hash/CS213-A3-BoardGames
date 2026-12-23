#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

// Handles the board and rules of Numerical Tic-Tac-Toe.
class NumericalBoard : public bgf::Board<int>
{
private:
    static constexpr int BLANK= 0;

    // The game starts with the player who uses odd numbers.
    bool odd_turn = true;

    // Numbers that have not been used yet.
    std::vector<int> available_numbers;

public:
    NumericalBoard();

    // Checks the selected cell and number before placing the move.
    bool update_board(const bgf::Move<int>& move) override;

    // Checks whether any row, column, or diagonal adds up to 15.
    bool is_win(const bgf::Player<int>& player) const override;

    // The game is a draw when all cells are occupied without a winning line.
    bool is_draw(const bgf::Player<int>& player) const override;

    // Generates all possible moves using the current player's available numbers.
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

// Console interface that asks for names/types and reads human moves.
class NumericalConsoleUI : public bgf::ConsoleUI<int>
{
public:
    NumericalConsoleUI();

    // Asks for each player's name and type (human or computer) and returns.
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;

    //Asks a human player for x, y and a number, checks the input is valid
    // (in range, correct odd/even), and returns it as a Move.
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};