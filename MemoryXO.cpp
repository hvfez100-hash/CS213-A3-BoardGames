// Build with this file INSTEAD of main.cpp (only one main() allowed), plus every game's .cpp.

#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "MemoryXO.h"
// #include "FourByFour_Game.h"   // <- include each new game's header here

#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <vector>

// Generic launcher: works for any game that follows the usual pattern
// (a Board class + a ConsoleUI class whose setup_players() builds the players).
template <typename T, typename BoardT, typename UIT>
void play()
{
    auto ui = std::make_shared<UIT>();
    auto board = std::make_shared<BoardT>();
    auto players = ui->setup_players();

    bgf::GameEngine<T> game(board, players, ui);
    game.run();
}

struct GameEntry
{
    std::string title;
    std::function<void()> launch;
};

int main()
{
    // Adding a game = adding ONE line here.
    // (If a game needs special setup, put a lambda or a normal function in launch instead of play<...>.)
    const std::vector<GameEntry> games = {
        {"Classic X-O (3x3)", play<char, XOBoard, XOConsoleUI>},
        {"Memory X-O (3x3)", play<char, MemoryXOBoard, XOConsoleUI>},
    };

    while (true)
    {
        std::cout << "\n==============================\n"
                  << "   FCAI Board Games Menu\n"
                  << "==============================\n";
        for (size_t i = 0; i < games.size(); ++i)
            std::cout << i + 1 << ". " << games[i].title << "\n";
        std::cout << "0. Exit\nChoose a game: ";

        size_t choice;
        if (!(std::cin >> choice))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0)
            break;
        if (choice > games.size())
        {
            std::cout << "Invalid choice. Try again.\n";
            continue;
        }
        games[choice - 1].launch();
    }
    return 0;
}