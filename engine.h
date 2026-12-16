#ifndef COURSE_PROJECT_ENGINE_H
#define COURSE_PROJECT_ENGINE_H

#define BOARD_SIZE      8
#define MAX_CHAIN       32   
#define MAX_MOVES       300  
#define CHAIN_SENTINEL  255

typedef enum {
    EMPTY,
    WHITE_CH,
    BLACK_CH,
    WHITE_QUEEN,
    BLACK_QUEEN,
} State_cell;

typedef enum {
    PLAYER_WHITE,
    PLAYER_BLACK,
} Player;

// ОПТИМИЗАЦИЯ (машинно-независимая): клетка хранится в 1 байте, а не в enum
typedef unsigned char Cell;

typedef struct {
    Cell board[BOARD_SIZE][BOARD_SIZE];
    Player current_player;
} Game_state;
typedef struct {
    unsigned char from_x;
    unsigned char from_y;
    unsigned char to_x;
    unsigned char to_y;
} Move;

// Расставить шашки в начальную позицию
void init_game(Game_state* game);

int  get_valid_moves(Game_state* game, Move* moves, int max_moves);

// Сортировка ходов для усиления альфа-бета (сначала взятия/дамки)
void sort_moves(Game_state* game, Move* moves, int move_count);

// Применить цепочку ходов длиной len и передать ход сопернику.
void do_move(Game_state* game, Move* chain, int len);

//  1 — победа белых, -1 — победа чёрных, 0 — игра продолжается.
int  check_winner(Game_state* game);

// Есть ли у текущего игрока хотя бы один ход (взятие или обычный ход).
// Останавливается на первом найденном ходе, список ходов не строит.
int  has_any_move(Game_state* game);

#endif // COURSE_PROJECT_ENGINE_H