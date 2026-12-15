#pragma once

#include "BoardGame_Framework.h" // Your bgf header
#include <array>
#include <memory>
#include <optional>
#include <vector>

class FIARBoard : public bgf::Board<char>
{
private:
    static constexpr char BLANK = ' ';

public:
    FIARBoard();

    bool update_board(const bgf::Move<char> &move) override;
    bool undo_move(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const;
    bool is_win(const bgf::Player<char> &player, const bgf::Move<char> &move) const;
    bool is_draw(const bgf::Player<char> &player) const override;

    int evaluate(char ai_symbol) const;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FIARMinmaxPlayer : public bgf::Player<char>
{
private:
    char opponent_symbol() const;
    int minimax(
        FIARBoard &sim_board,
        int depth,
        int depth_limit,
        bool is_maximizing) const;

public:
    FIARMinmaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class FIARConsoleUI : public bgf::ConsoleUI<char>
{
public:
    FIARConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char> &player) override;
};