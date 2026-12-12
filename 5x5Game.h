#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

//Class for the board creation and the rules of the game.
class Board5x5 : public bgf::Board<char>
{
private:
    //Initialized value for an empty cell of type char.
    static constexpr char BLANK = ' ';


public:
    Board5x5();

    //Counts the three in a rows of symbol s.
    //It was private at first but then it became public
    //so that the MinimaxPlayer5x5 could use it for the smart AI.
    int count_sequences(char s) const;

    //Places a symbol on an empty cell.
    bool update_board(const bgf::Move<char>& move) override;

    //Removes a symbol, it is for the Smart AI.
    bool undo_move(const bgf::Move<char>& move) override;

    //It returns true when the player who just moved has more sequences than the opponent at move 24.
    bool is_win(const bgf::Player<char>& player) const override;

    //It returns true when the player who just moved has fewer sequences than the opponent at move 24.
    bool is_lose(const bgf::Player<char>& player) const override;

    //It returns true if there is no winner and both scores are equal.
    bool is_draw(const bgf::Player<char>& player) const override;

    //Copy of the board for the AI.
    std::unique_ptr<bgf::Board<char>> clone() const override;

    //Returns a move back to the AI or random player for every empty cell available.
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

//Minimax search with a depth limit for smart computer player.
class MinimaxPlayer5x5 : public bgf::Player<char>
{
private:

    //It tells the AI how many moves ahead to look,
    //so it stops searching early instead of going to move 24.
    static constexpr int MAX_DEPTH = 3;

    //Returns 'O' if the opponent is 'X', otherwise 'X'
    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    //Smart computer player's name and symbol.
    MinimaxPlayer5x5(std::string name, char symbol);

    //Picks the best move.
    std::optional<bgf::Move<char>> choose_move() override;
};

//Console interface.
class ConsoleUI5x5 : public bgf::ConsoleUI<char>
{
public:
    ConsoleUI5x5();

    //Setting up the players.
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    //Reads human moves.
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
