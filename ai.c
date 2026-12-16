#include "ai.h"
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "engine.h"

#define MAX_SCORE  1000000
#define MIN_SCORE -1000000

static int ai_logging_enabled = 1;

#define AI_LOG(fmt, ...) if (ai_logging_enabled) { printf(fmt, ##__VA_ARGS__); }

#define RESET   "\033[0m"
#define YELLOW  "\033[33m"
#define CYAN    "\033[36m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define BOLD    "\033[1m"

static int minimax_calls = 0;
static int leaf_evaluations = 0;

void enable_ai_logging(int enable) {
    ai_logging_enabled = enable;
}

// Счётчики последнего поиска (для стенда bench)
int ai_last_minimax_calls(void) { return minimax_calls; }
int ai_last_leaf_evaluations(void) { return leaf_evaluations; }

// ==================== ОЦЕНКА ПОЗИЦИИ ====================
int evaluate_position(Game_state* game) {
    int score = 0;
    int white_count = 0;
    int black_count = 0;
    int white_queens = 0;
    int black_queens = 0;

    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            switch (game->board[i][j]) {
            case WHITE_CH:
                score += 100;
                white_count++;
                score += (7 - i) * 2;
                break;

            case BLACK_CH:
                score -= 100;
                black_count++;
                score -= i * 2;
                break;

            case WHITE_QUEEN:
                score += 300;
                white_queens++;
                break;

            case BLACK_QUEEN:
                score -= 300;
                black_queens++;
                break;

            default:
                break;
            }
        }
    }

    score += (white_count - black_count) * 50;
    score += (white_queens - black_queens) * 150;

    return score;
}

// ==================== ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ====================

static int in_bounds(int x, int y) {
    return x >= 0 && x < BOARD_SIZE && y >= 0 && y < BOARD_SIZE;
}

int is_queen_under_attack(Game_state* state, int x, int y, int is_white) {
    int dirs[4][2] = { {-1,-1}, {-1,1}, {1,-1}, {1,1} };

    for (int d = 0; d < 4; d++) {
        int dx = dirs[d][0];
        int dy = dirs[d][1];

        int enemy_x = x + dx;
        int enemy_y = y + dy;

        while (in_bounds(enemy_x, enemy_y)) {
            State_cell cell = state->board[enemy_x][enemy_y];

            if (cell != EMPTY) {
                if ((is_white && (cell == BLACK_CH || cell == BLACK_QUEEN)) ||
                    (!is_white && (cell == WHITE_CH || cell == WHITE_QUEEN))) {

                    int landing_x = enemy_x + dx;
                    int landing_y = enemy_y + dy;

                    if (in_bounds(landing_x, landing_y) &&
                        state->board[landing_x][landing_y] == EMPTY) {
                        return 1;
                    }
                }
                break;
            }
            enemy_x += dx;
            enemy_y += dy;
        }
    }
    return 0;
}

int is_safe_move(Game_state* state, Move move) {
    Game_state test_state = *state;
    do_move(&test_state, &move, 1);

    int x = move.to_x;
    int y = move.to_y;
    State_cell piece = test_state.board[x][y];

    if (piece == EMPTY) return 1;

    int is_white = (piece == WHITE_CH || piece == WHITE_QUEEN);
    int is_queen = (piece == WHITE_QUEEN || piece == BLACK_QUEEN);

    if (is_queen) {
        return !is_queen_under_attack(&test_state, x, y, is_white);
    }
    else {
        int dirs[4][2] = { {-1,-1}, {-1,1}, {1,-1}, {1,1} };

        for (int d = 0; d < 4; d++) {
            int enemy_x = x + dirs[d][0];
            int enemy_y = y + dirs[d][1];
            int landing_x = x - dirs[d][0];
            int landing_y = y - dirs[d][1];

            if (in_bounds(enemy_x, enemy_y) && in_bounds(landing_x, landing_y)) {
                if (is_white &&
                    (test_state.board[enemy_x][enemy_y] == BLACK_CH ||
                        test_state.board[enemy_x][enemy_y] == BLACK_QUEEN) &&
                    test_state.board[landing_x][landing_y] == EMPTY) {
                    return 0;
                }
                if (!is_white &&
                    (test_state.board[enemy_x][enemy_y] == WHITE_CH ||
                        test_state.board[enemy_x][enemy_y] == WHITE_QUEEN) &&
                    test_state.board[landing_x][landing_y] == EMPTY) {
                    return 0;
                }
            }
        }
        return 1;
    }
}

// ==================== АЛГОРИТМ МИНИМАКС (С АЛЬФА-БЕТА И СОРТИРОВКОЙ) ====================
int minimax(Game_state* state, int depth, int max_depth, int is_maximizing, int alpha, int beta) {
    minimax_calls++;

    // ОПТИМИЗАЦИЯ (алгоритмическая №2): однократная генерация ходов в узле.
    if (depth >= max_depth) {
        if (!has_any_move(state))
            return (state->current_player == PLAYER_WHITE) ? -100000 + depth : 100000 - depth;
        leaf_evaluations++;
        return evaluate_position(state);
    }

    Move moves[MAX_MOVES];
    int move_count = get_valid_moves(state, moves, MAX_MOVES);

    if (move_count == 0) {
        if (state->current_player == PLAYER_WHITE) {
            return -100000 + depth;
        }
        else {
            return 100000 - depth;
        }
    }

    // ОПТИМИЗАЦИЯ №2: сортировка ходов (взятия/дамки — первыми)
    sort_moves(state, moves, move_count);

    int has_chains = 0;
    for (int k = 0; k < move_count; k++) {
        if (moves[k].from_x == CHAIN_SENTINEL) {
            has_chains = 1;
            break;
        }
    }

    if (is_maximizing) {
        int best_score = MIN_SCORE;

        if (has_chains) {
            int i = 0;
            while (i < move_count) {
                while (i < move_count && moves[i].from_x == CHAIN_SENTINEL) i++;
                if (i >= move_count) break;

                Move temp_chain[MAX_CHAIN];
                int len = 0;
                while (i < move_count && moves[i].from_x != CHAIN_SENTINEL) {
                    temp_chain[len++] = moves[i];
                    i++;
                }

                Game_state new_state = *state;
                do_move(&new_state, temp_chain, len);

                int score = minimax(&new_state, depth + 1, max_depth, 0, alpha, beta);

                if (score > best_score) best_score = score;
                if (best_score > alpha) alpha = best_score;
                if (beta <= alpha) break;
            }
        }
        else {
            for (int k = 0; k < move_count; k++) {
                Game_state new_state = *state;
                do_move(&new_state, &moves[k], 1);

                int score = minimax(&new_state, depth + 1, max_depth, 0, alpha, beta);

                if (score > best_score) best_score = score;
                if (best_score > alpha) alpha = best_score;
                if (beta <= alpha) break;
            }
        }
        return best_score;
    }
    else {
        int best_score = MAX_SCORE;

        if (has_chains) {
            int i = 0;
            while (i < move_count) {
                while (i < move_count && moves[i].from_x == CHAIN_SENTINEL) i++;
                if (i >= move_count) break;

                Move temp_chain[MAX_CHAIN];
                int len = 0;
                while (i < move_count && moves[i].from_x != CHAIN_SENTINEL) {
                    temp_chain[len++] = moves[i];
                    i++;
                }

                Game_state new_state = *state;
                do_move(&new_state, temp_chain, len);

                int score = minimax(&new_state, depth + 1, max_depth, 1, alpha, beta);

                if (score < best_score) best_score = score;
                if (best_score < beta) beta = best_score;
                if (beta <= alpha) break;
            }
        }
        else {
            for (int k = 0; k < move_count; k++) {
                Game_state new_state = *state;
                do_move(&new_state, &moves[k], 1);

                int score = minimax(&new_state, depth + 1, max_depth, 1, alpha, beta);

                if (score < best_score) best_score = score;
                if (best_score < beta) beta = best_score;
                if (beta <= alpha) break;
            }
        }
        return best_score;
    }
}

// ==================== ПОИСК ЛУЧШЕГО ХОДА ====================

BestMove find_best_move(Game_state* game, Move* moves, int move_count, int depth, int ai_is_white) {
    BestMove best;
    best.index = -1;
    best.chain_len = 0;

    best.score = ai_is_white ? MIN_SCORE : MAX_SCORE;

    minimax_calls = 0;
    leaf_evaluations = 0;

    AI_LOG(CYAN "\n  ==========================================\n" RESET);
    AI_LOG(CYAN "  =     Поиск лучшего хода для %s          =\n" RESET, ai_is_white ? "БЕЛЫХ" : "ЧЁРНЫХ");
    AI_LOG(CYAN "  =     Глубина поиска: %d                  =\n" RESET, depth);
    AI_LOG(CYAN "  ==========================================\n" RESET);

    int has_chains = 0;
    for (int k = 0; k < move_count; k++) {
        if (moves[k].from_x == CHAIN_SENTINEL) {
            has_chains = 1;
            break;
        }
    }

    if (has_chains) {
        int chain_count = 0;
        for (int k = 0; k < move_count; k++) {
            if (moves[k].from_x == CHAIN_SENTINEL) chain_count++;
        }

        AI_LOG(CYAN "\nНайдено %d цепочек ходов\n" RESET, chain_count);

        int i = 0;
        int chain_index = 0;

        while (i < move_count) {
            while (i < move_count && moves[i].from_x == CHAIN_SENTINEL) i++;
            if (i >= move_count) break;

            Move temp_chain[MAX_CHAIN];
            int len = 0;
            while (i < move_count && moves[i].from_x != CHAIN_SENTINEL) {
                temp_chain[len++] = moves[i];
                i++;
            }

            AI_LOG(CYAN "\n  Цепочка %d: " RESET, chain_index);
            for (int c = 0; c < len; c++) {
                AI_LOG("(%d,%d)→(%d,%d) ",
                    temp_chain[c].from_x, temp_chain[c].from_y,
                    temp_chain[c].to_x, temp_chain[c].to_y);
            }
            AI_LOG("\n");

            Game_state new_state = *game;
            do_move(&new_state, temp_chain, len);

            int next_is_maximizing = !ai_is_white;
            int score = minimax(&new_state, 1, depth, next_is_maximizing, MIN_SCORE, MAX_SCORE);

            AI_LOG(CYAN "    Оценка: %d" RESET, score);

            if (ai_is_white) {
                if (score > best.score) {
                    best.score = score;
                    best.index = chain_index;
                    best.chain_len = len;
                    memcpy(best.chain, temp_chain, len * sizeof(Move));
                    AI_LOG(GREEN " ← ЛУЧШЕ!\n" RESET);
                }
                else {
                    AI_LOG("\n");
                }
            }
            else {
                if (score < best.score) {
                    best.score = score;
                    best.index = chain_index;
                    best.chain_len = len;
                    memcpy(best.chain, temp_chain, len * sizeof(Move));
                    AI_LOG(GREEN " ← ЛУЧШЕ!\n" RESET);
                }
                else {
                    AI_LOG("\n");
                }
            }
            chain_index++;
        }
    }
    else {
        AI_LOG(CYAN "\nПроверяем %d возможных ходов...\n" RESET, move_count);

        for (int k = 0; k < move_count; k++) {
            int safe = is_safe_move(game, moves[k]);

            AI_LOG(CYAN "\n  Ход %d: (%d,%d)→(%d,%d) " RESET,
                k, moves[k].from_x, moves[k].from_y,
                moves[k].to_x, moves[k].to_y);

            if (!safe) {
                AI_LOG(YELLOW "[ОПАСНО]" RESET);
            }
            else {
                AI_LOG(GREEN "[безопасно]" RESET);
            }

            Game_state new_state = *game;
            do_move(&new_state, &moves[k], 1);

            int next_is_maximizing = !ai_is_white;
            int score = minimax(&new_state, 1, depth, next_is_maximizing, MIN_SCORE, MAX_SCORE);

            if (!safe) {
                if (ai_is_white) {
                    score -= 200;
                }
                else {
                    score += 200;
                }
                AI_LOG(CYAN " → базовая: %d, со штрафом: %d" RESET,
                    ai_is_white ? score + 200 : score - 200, score);
            }

            AI_LOG(CYAN " → оценка: %d" RESET, score);

            if (ai_is_white) {
                if (score > best.score) {
                    best.score = score;
                    best.index = k;
                    best.chain_len = 1;
                    best.chain[0] = moves[k];
                    AI_LOG(GREEN " ← ЛУЧШЕ!" RESET);
                }
            }
            else {
                if (score < best.score) {
                    best.score = score;
                    best.index = k;
                    best.chain_len = 1;
                    best.chain[0] = moves[k];
                    AI_LOG(GREEN " ← ЛУЧШЕ!" RESET);
                }
            }
        }
    }

    AI_LOG(CYAN "\n\n  ==========================================\n" RESET);
    AI_LOG(CYAN "  =     Статистика поиска                   =\n" RESET);
    AI_LOG(CYAN "  =     Вызовов minimax: %-5d               =\n" RESET, minimax_calls);
    AI_LOG(CYAN "  =     Оценок листьев: %-5d                =\n" RESET, leaf_evaluations);
    AI_LOG(CYAN "  ==========================================\n" RESET);
    AI_LOG(CYAN "\n  =     Результат                          =\n" RESET);
    AI_LOG(CYAN "  =     Лучший ход: %d                       =\n" RESET, best.index);
    AI_LOG(CYAN "  =     Оценка: %d                           =\n" RESET, best.score);
    AI_LOG(CYAN "  ==========================================\n\n" RESET);

    return best;
}

// ==================== УРОВНИ СЛОЖНОСТИ ====================

static int ai_choose_easy(Move* moves, int count) {
    if (count == 0) return -1;

    int has_chains = 0;
    for (int k = 0; k < count; k++) {
        if (moves[k].from_x == CHAIN_SENTINEL) {
            has_chains = 1;
            break;
        }
    }

    if (has_chains) {
        int chain_count = 0;
        for (int k = 0; k < count; k++) {
            if (moves[k].from_x == CHAIN_SENTINEL) chain_count++;
        }
        int choice = rand() % chain_count;
        AI_LOG(YELLOW "[EASY] Случайно выбрана цепочка %d\n" RESET, choice);
        return choice;
    }
    else {
        int choice = rand() % count;
        AI_LOG(YELLOW "[EASY] Случайно выбран ход %d\n" RESET, choice);
        return choice;
    }
}

static int ai_choose_medium(Move* moves, int count, Game_state* game, int ai_is_white) {
    if (count == 0) return -1;

    AI_LOG(CYAN "\n  ==========================================\n" RESET);
    AI_LOG(CYAN "  =     [MEDIUM] Minimax глубина 2          =\n" RESET);
    AI_LOG(CYAN "  ==========================================\n" RESET);

    int current_score = evaluate_position(game);
    if (!ai_is_white) current_score = -current_score;
    AI_LOG(CYAN "Текущая оценка: %d\n" RESET, current_score);

    BestMove best = find_best_move(game, moves, count, 2, ai_is_white);

    AI_LOG(CYAN "\n[MEDIUM] Выбран ход %d, оценка %d (улучшение: %d)\n\n" RESET,
        best.index, best.score, best.score - current_score);

    return best.index;
}

static int ai_choose_hard(Move* moves, int count, Game_state* game, int ai_is_white) {
    if (count == 0) return -1;

    AI_LOG(RED "\n  ==========================================\n" RESET);
    AI_LOG(RED "  =     [HARD] Minimax глубина 4            =\n" RESET);
    AI_LOG(RED "  ==========================================\n" RESET);

    int current_score = evaluate_position(game);
    if (!ai_is_white) current_score = -current_score;
    AI_LOG(RED "Текущая оценка: %d\n" RESET, current_score);

    BestMove best = find_best_move(game, moves, count, 4, ai_is_white);

    AI_LOG(RED "\n[HARD] Выбран ход %d, оценка %d (улучшение: %d)\n\n" RESET,
        best.index, best.score, best.score - current_score);

    if (best.index == -1) return 0;
    return best.index;
}

// ==================== ОСНОВНАЯ ФУНКЦИЯ ВЫБОРА ХОДА ====================

int ai_choose_move(Move* moves, int count, Game_state* game, Difficulty difficulty, int ai_is_white) {
    static int seeded = 0;
    if (!seeded) {
        srand((unsigned int)time(NULL));
        seeded = 1;
    }

    int current_is_white = (game->current_player == PLAYER_WHITE);
    if (current_is_white != ai_is_white) {
        AI_LOG(RED "ОШИБКА: ИИ пытается ходить не в свой ход! (ИИ за %s, текущий %s)\n" RESET,
            ai_is_white ? "белых" : "черных",
            current_is_white ? "белые" : "черные");
        return -1;
    }

    switch (difficulty) {
    case DIFFICULTY_EASY:
        return ai_choose_easy(moves, count);
    case DIFFICULTY_MEDIUM:
        return ai_choose_medium(moves, count, game, ai_is_white);
    case DIFFICULTY_HARD:
        return ai_choose_hard(moves, count, game, ai_is_white);
    default:
        return ai_choose_easy(moves, count);
    }
}

// ==================== ПОЛУЧЕНИЕ ЦЕПОЧКИ ХОДОВ ====================

int get_chain_by_index_ai(Move* moves, int count, int idx, Move* out_chain) {
    int has_chains = 0;
    for (int k = 0; k < count; k++) {
        if (moves[k].from_x == CHAIN_SENTINEL) {
            has_chains = 1;
            break;
        }
    }

    if (!has_chains) {
        if (idx < 0 || idx >= count) return -1;
        out_chain[0] = moves[idx];
        return 1;
    }

    int chain_num = 0;
    int i = 0;

    while (i < count) {
        while (i < count && moves[i].from_x == CHAIN_SENTINEL) i++;
        if (i >= count) break;

        int start = i;
        int len = 0;
        while (i < count && moves[i].from_x != CHAIN_SENTINEL) {
            i++;
            len++;
        }

        if (chain_num == idx) {
            memcpy(out_chain, moves + start, len * sizeof(Move));
            return len;
        }
        chain_num++;
    }

    return -1;
}