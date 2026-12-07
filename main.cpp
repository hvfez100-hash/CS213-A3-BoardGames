#include "BoardGame_Framework.h"
#include "MemoryXO.h"
#include "Numerical_Game.h"
#include <iostream>

// Memory XO set-up function
void play_memory_xo()
{
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// Numerical XO set-up function
void play_numerical_game()
{
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

int main()
{
    while (true)
    {
        // Menu visualization
        std::cout << "\n==============================\n"
                  << "   FCAI Board Games Menu\n"
                  << "==============================\n"
                  << "1. Memory X-O\n"
                  << "2. Numerical Game\n"
                  << "0. Exit\n"
                  << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0)
            break;

        switch (choice)
        {
        case 1:
            play_memory_xo();
            break;
        case 2:
            play_numerical_game();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}
