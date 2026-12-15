#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <set>

//Class for the board creation and the rules of the game.
class WordBoard : public bgf::Board<char>
{
private:
    //Initialized value for an empty cell of type char.
    static constexpr char BLANK = ' ';
    std::set<std::string> words;//All valid words loaded from dic.txt.

    //Checks if three letters make a valid word that is in the dic.txt.
    bool is_word(char x, char y, char z) const;

public:
    WordBoard();

    //Places a letter on an empty cell and checks the validity of the letter.
    bool update_board(const bgf::Move<char>& move) override;

    //Removes a symbol, it is for the Smart AI.
    bool undo_move(const bgf::Move<char>& move) override;

    //It returns true when the player who just moved created a valid word in dic.txt.
    bool is_win(const bgf::Player<char>& player) const override;

    //It returns true if there is no winner and the board is full.
    bool is_draw(const bgf::Player<char>& player) const override;

    //Copy of the board for the AI.
    std::unique_ptr<bgf::Board<char>> clone() const override;

    //Returns a move back to the AI or random player for every empty cell available.
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

//Minimax search with a depth limit for smart computer player.
class WordMinimaxPlayer : public bgf::Player<char>
{
private:
    // how many replies ahead the AI looks
    //(small, because there can be 234 moves per turn)
    static constexpr int MAX_DEPTH = 1;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    //Smart computer player's name and label (1 or 2).
    WordMinimaxPlayer(std::string name, char symbol);

    //Picks the best move.
    std::optional<bgf::Move<char>> choose_move() override;
};
//Console interface.
class WordConsoleUI : public bgf::ConsoleUI<char>
{
public:
    WordConsoleUI();
    //Setting up the players.
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;

    //Reads human moves.
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
