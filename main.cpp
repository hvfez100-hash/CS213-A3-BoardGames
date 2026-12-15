#include "BoardGame_Framework.h"
#include "Misere.h"
#include "Diamond.h"
#include "Numerical_Game.h"
#include "MemoryXO.h"
#include "5x5Game.h"
#include "Connect_Four.h"
#include "SUS.h"
#include "WordGame.h"
#include "Pyramid.h"
#include "FourByFour_Tic_Tac_Toe.h"
#include "infinity.h"
#include <iostream>
#include <limits>

// Misere set-up function
void play_Misere() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
// Diamond set-up function
void play_Diamond() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
// Numerical set-up function
void play_Numerical() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}
// Memory set-up function
void play_Memory() {
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
// 5x5Game set-up function
void play_5x5Game() {
    auto ui = std::make_shared<ConsoleUI5x5>();
    auto board = std::make_shared<Board5x5>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
// FIAR set-up function
void play_Connect_Four() {
    auto ui = std::make_shared<FIARConsoleUI>();
    auto board = std::make_shared<FIARBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
// SUS set-up function
void play_SUS() {
    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
// Word set-up function
void play_WordGame() {
    auto ui = std::make_shared<WordConsoleUI>();
    auto board = std::make_shared<WordBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
// 4x4 set-up function
void play_FourByFour() {
    auto ui = std::make_shared<FourByFourConsoleUI>();
    auto board = std::make_shared<FourByFourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
// Pyramid set-up function
void play_pyramid() {
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
// Infinity set-up function
void play_infinity() {
    auto ui = std::make_shared<infinityConsoleUI>();
    auto board = std::make_shared<infinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui );
    game.run();
}


int main() {
    // Menu
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. SUS_Tic_Tac_Toe\n"
            << "2. Four_in_a_row\n"
            << "3. 5x5 Tic_Tac_Toe\n"
            << "4. Word_Tic_Tac_Toe\n"
            << "5. Misere_Tic_Tac_Toe\n"
            << "6. Diamond_Tic_Tac_Toe\n"
            << "7. 4x4 Tic_Tac_Toe\n"
            << "8. Pyramid_Tic_Tac_Toe\n"
            << "9. Numerical_Tic_Tac_Toe\n"
            << "11. Infinity_Tic_Tac_Toe\n"
            << "13. Memory_Tic_Tac_Toe\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_SUS();
            break;

        case 2:
            play_Connect_Four();
            break;

        case 3:
            play_5x5Game();
            break;   

        case 4:
            play_WordGame();
            break;  

        case 5:
            play_Misere();
            break;

        case 6:
            play_Diamond();
            break;

        case 7:
            play_FourByFour();
            break;

        case 8:
            play_pyramid();
            break;  
     
        case 9:
            play_Numerical();
            break;

        case 11:
            play_infinity(); 
            break;
            
        case 13:
            play_Memory();   
            break; 
                
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}
