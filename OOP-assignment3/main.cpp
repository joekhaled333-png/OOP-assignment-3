#include "BoardGame_Framework.h"
#include "Numerical.h"
#include "XO_Game.h"
#include "Memory_Game.h"
#include "FourByFour_Game.h"
#include "5x5_Tic_Tac_Toe.h"
#include "WordTicTacToe.h"
#include "Pyramid_Game.h"
#include <iostream>
void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1.  SUS\n"
            << "2.  Four-in-a-row\n"
            << "3.  5x5 Tic Tac Toe\n"
            << "4.  Word Tic-Tac-Toe\n"
            << "5.  Misere Tic-Tac-Toe\n"
            << "6.  Diamond Tic-Tac-Toe\n"
            << "7.  4x4 Tic-Tac-Toe\n"
            << "8.  Pyramid Tic-Tac-Toe\n"
            << "9.  Numerical Tic-Tac-Toe\n"
            << "10. Obstacles Tic-Tac-Toe\n"
            << "11. Infinity Tic-Tac-Toe\n"
            << "12. Ultimate Tic-Tac-Toe\n"
            << "13. Memory Tic-Tac-Toe\n"
            << "0.  Exit\n"
            << "Choice: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            // play_sus();
            break; 
        case 2:
            // play_four_in_a_row();
            break; 
        case 3:
            play_FiveByFive();
            break;
        case 4:
            play_word_tic_tac_toe();
            break;
        case 5:
            // play_misere_tic_tac_toe();
            break;
        case 6:
            // play_diamond_tic_tac_toe();
            break;
        case 7: {
            auto ui = std::make_unique<FourByFourConsoleUI>();
            auto board = std::make_unique<FourByFourBoard>();
            auto players = ui->setup_players();

            bgf::GameEngine<char> engine(std::move(board), players, std::move(ui));
            engine.run();
            break;
        }
        case 8: {
            auto ui = std::make_unique<PyramidConsoleUI>();
            auto board = std::make_unique<PyramidBoard>();
            auto players = ui->setup_players();
            bgf::GameEngine<char> engine(std::move(board), players, std::move(ui));
            engine.run();
            break;
        }
        case 9:
           play_Numerical();
            break;
        case 10:
            // play_obstacles_tic_tac_toe();
            break;
        case 11:
            // play_infinity_tic_tac_toe();
            break;
        case 12:
            // play_ultimate_tic_tac_toe();
            break;
        case 13:
            play_memory_tic_tac_toe();
            break;

        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}
