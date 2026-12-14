#include "BoardGame_Framework.h"
#include "Numerical.h"2
#include "Memory_Game.h"
#include "FourByFour_Game.h"
#include "5x5_Tic_Tac_Toe.h"
#include "WordTicTacToe.h"
#include "Pyramid_Game.h"
#include "Four-in-a-row.h"
#include "Ultimate_Game.h"  
#include "Diamond.h" 
#include "Misère.h" 
#include <iostream>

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
            play_four_in_a_row();
            break; 
        case 3:
            play_FiveByFive();
            break;
        case 4:
            play_word_tic_tac_toe();
            break;
        case 5:
            run_misere_game();
            break;
        case 6:
            run_diamond_game();
            break;
       case 7: 
           play_four_by_four_tic_tac_toe();
           break;
        
        case 8: 
            play_pyramid_tic_tac_toe();
            break;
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
            play_ultimate_tic_tac_toe();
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
