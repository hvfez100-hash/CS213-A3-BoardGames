#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class SmallBoard
{
private:
    static constexpr char BLANK = ' ';
    std::array<std::array<char, 3>, 3> cells{};
    int n_moves = 0;

public:
    SmallBoard();
    bool update_board(int x, int y, char symbol);
    bool undo_move(int x, int y);
    bool is_win(char symbol) const;
    bool is_draw() const;
    bool is_finished() const;
    char get_winner() const;
    char get_cell(int x, int y) const;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const;
    int evaluate(char symbol) const;
};

class UltimateXOBoard : public bgf::Board<char>
{
private:
    static constexpr char BLANK = ' ';
    static constexpr char DRAW = '#';

    std::array<std::array<SmallBoard, 3>, 3> small_boards;
    // Macro-board result: 'X', 'O', '#', or blank for an unfinished board.
    std::array<std::array<char, 3>, 3> macro_board{};

    int forced_x = -1;
    int forced_y = -1;

    struct MoveState
    {
        int x;
        int y;
        char symbol;
        int previous_forced_x;
        int previous_forced_y;
    };

    std::vector<MoveState> history;
    bool is_small_board_available(int x, int y) const;
    void update_big_board(int x, int y);

public:
    UltimateXOBoard();
    bool update_board(const bgf::Move<char> &move) override;
    bool undo_move(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    const SmallBoard &get_small_board(int x, int y) const;
    int get_forced_x() const;
    int get_forced_y() const;
    bool is_game_over() const;
    int evaluate(char symbol) const;
    std::string get_forced_board_message() const;
};

class UltimateXOMinimaxPlayer : public bgf::Player<char>
{
private:
    char opponent_symbol() const;
    int minimax(UltimateXOBoard &sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    UltimateXOMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class UltimateXOConsoleUI : public bgf::ConsoleUI<char>
{
public:
    UltimateXOConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char> &player) override;
};
