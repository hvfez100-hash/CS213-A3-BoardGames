#pragma once

#include "BoardGame_Framework.h" // Your bgf header
#include <array>
#include <memory>
#include <optional>
#include <vector>

class SUSBoard : public bgf::Board<char>
{
private:
    static constexpr char BLANK = ' ';
    // New counters to store the count of sequeneces created by players in the game across rounds.
    int s_score = 0;
    int u_score = 0;
    int count_sus_sequences(int x, int y) const; // New method that doesn't override a base method

public:
    SUSBoard();

    bool update_board(const bgf::Move<char> &move) override;
    bool undo_move(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;

    bool game_is_done() const;                      // New method that doesn't override a base method
    void update_score(const bgf::Move<char> &move); // New method that doesn't override a base method
    // New getters for scores
    int get_s_score() const;
    int get_u_score() const;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class SUSMinimaxPlayer : public bgf::Player<char>
{
public:
    SUSMinimaxPlayer(const std::string &name, char symbol)
        : bgf::Player<char>(name, symbol, bgf::PlayerType::AI)
    {
    }

    std::optional<bgf::Move<char>> choose_move() override;

private:
    // Returns the opponent's symbol.
    char opponent_symbol() const
    {
        return this->symbol == 'S' ? 'U' : 'S';
    }

    // Evaluates the final score difference from the AI's perspective.
    int evaluate(const SUSBoard &sim_board) const;

    // Searches all possible moves until the game ends.
    int minimax(SUSBoard &sim_board, bool is_maximizing) const;
};

class SUSConsoleUI : public bgf::ConsoleUI<char>
{
public:
    SUSConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char> &player) override;
};