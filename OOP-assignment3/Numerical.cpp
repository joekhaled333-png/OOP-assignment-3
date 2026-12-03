#include "Numerical.h"
Numerical_board::Numerical_board() : bgf::Board<int>(3, 3, 0) {
for(int i=0;i<10;i++){used_numbers[i]=false;}
};
bool Numerical_board::update_board(const bgf::Move<int>& move){
int x= move.get_x();
int y= move.get_y();
int s= move.get_symbol();
if (x < 0 || x >= 3 || y < 0 || y >= 3 || board[x][y] != 0) {
    return false;
};
if(s<1||s>9||used_numbers[s]){
    return false;
}
if ((n_moves % 2 == 0 && s % 2 == 0) || (n_moves % 2 != 0 && s % 2 != 0)) {
    return false;
}
board[x][y] = s;
used_numbers[s] = true;
n_moves++;
return true;
};
bool Numerical_board::is_win(const bgf::Player<int>& player) const{
for (int i = 0; i < 3; i++) {
    if (board[i][0] != 0 && board[i][1] != 0 && board[i][2] != 0 &&
        board[i][0] + board[i][1] + board[i][2] == 15) {
        return true;
    }
    if (board[0][i] != 0 && board[1][i] != 0 && board[2][i] != 0 &&
        board[0][i] + board[1][i] + board[2][i] == 15) {
        return true;
    }
}

if (board[0][0] != 0 && board[1][1] != 0 && board[2][2] != 0 &&
    board[0][0] + board[1][1] + board[2][2] == 15) {
    return true;
}

if (board[0][2] != 0 && board[1][1] != 0 && board[2][0] != 0 &&
    board[0][2] + board[1][1] + board[2][0] == 15) {
    return true;
}

return false;
};
bool Numerical_board:: is_draw(const bgf::Player<int>& player) const{
    if (n_moves == 9 && !is_win(player)) {
        return true;
    }
    return false;
};
bool Numerical_board::game_is_over(const bgf::Player<int>& player) const {
    return is_win(player) || is_draw(player);
};
Numerical_UI::Numerical_UI() : bgf::ConsoleUI<int>(3) {}
std::array<std::shared_ptr<bgf::Player<int>>, 2> Numerical_UI::setup_players() {
auto p1 = std::make_shared<bgf::Player<int>>("Player 1", 1, bgf::PlayerType::HUMAN);
auto p2 = std::make_shared<bgf::Player<int>>("Player 2", 2, bgf::PlayerType::HUMAN);
    return {p1, p2};
};
std::optional<bgf::Move<int>> Numerical_UI::get_human_move(const bgf::Player<int>& player) {
    int row = 0, col = 0, num = 0;

    while (true) {
        std::cout << player.get_name()
                  << " (symbol " << player.get_symbol()
                  << (player.get_symbol() % 2 != 0 ? " - odd 1..9" : " - even 2..8")
                  << ") enter row, col, and number: ";

        if (std::cin >> row >> col >> num) {
            return bgf::Move<int>(row, col, num);
        }

        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter three integers.\n";
    }
};
void play_Numerical() {
    auto ui = std::make_shared<Numerical_UI>();
    auto board = std::make_shared<Numerical_board>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}