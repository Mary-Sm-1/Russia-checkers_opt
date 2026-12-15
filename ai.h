#ifndef COURSE_PROJECT_AI_H
#define COURSE_PROJECT_AI_H

#include "engine.h"

typedef struct {
    int index;
    int score;
    Move chain[MAX_CHAIN];
    int chain_len;
} BestMove;

BestMove find_best_move(Game_state* game, Move* moves, int move_count, int depth, int ai_is_white);

// Уровни сложности
typedef enum {
    DIFFICULTY_EASY,
    DIFFICULTY_MEDIUM,
    DIFFICULTY_HARD
} Difficulty;

// Основные функции ИИ
int ai_choose_move(Move* moves, int count, Game_state* game, Difficulty difficulty, int ai_is_white);
int get_chain_by_index_ai(Move* moves, int count, int idx, Move* out_chain);
int evaluate_position(Game_state* game);
int is_safe_move(Game_state* state, Move move);

// Функция для включения/выключения логирования
void enable_ai_logging(int enable);

// Получить цвет, за который играет ИИ
int ai_get_color(Game_state* game, int ai_is_white);

#endif // COURSE_PROJECT_AI_H