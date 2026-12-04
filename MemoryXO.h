#pragma once

#include "XO_Game.h"

// Memory Tic-Tac-Toe: same rules as X-O, but placed markers are hidden on screen.
// The real board (X / O) is untouched, so win/draw checks, AI and clone() all keep working.
class MemoryXOBoard : public XOBoard
{
public:
    std::vector<std::vector<char>> get_display_matrix() const override
    {
        auto shown = board; // copy of the real board
        for (auto &row : shown)
            for (char &cell : row)
                if (cell != ' ')
                    cell = '*'; // hide whoever's marker it is
        return shown;
    }
};