#define _CRT_SECURE_NO_WARNINGS
#include "engine.h"
#include <string.h>
#include <stdio.h>

static inline int is_own(State_cell c, Player p) {
    if (p == PLAYER_WHITE) return c == WHITE_CH || c == WHITE_QUEEN;
    return c == BLACK_CH || c == BLACK_QUEEN;
}

static inline int is_enemy(State_cell c, Player p) {
    if (p == PLAYER_WHITE) return c == BLACK_CH || c == BLACK_QUEEN;
    return c == WHITE_CH || c == WHITE_QUEEN;
}

static inline int in_bounds(int x, int y) {
    return (unsigned)x < BOARD_SIZE && (unsigned)y < BOARD_SIZE;
}

void init_game(Game_state* game) {
    game->current_player = PLAYER_WHITE;
    for (int i = 0; i < BOARD_SIZE; i++)
        for (int j = 0; j < BOARD_SIZE; j++)
            game->board[i][j] = EMPTY;

    for (int i = 0; i < 3; i++)
        for (int j = 0; j < BOARD_SIZE; j++)
            if ((i + j) % 2 == 1)
                game->board[i][j] = BLACK_CH;

    for (int i = 5; i < BOARD_SIZE; i++)
        for (int j = 0; j < BOARD_SIZE; j++)
            if ((i + j) % 2 == 1)
                game->board[i][j] = WHITE_CH;
}

static int find_jumps(State_cell board[BOARD_SIZE][BOARD_SIZE], Player player, int x, int y,
    Move* path, int depth, Move* out, int out_left) {
    static const int dirs[4][2] = { {-1,-1},{-1,1},{1,-1},{1,1} };
    State_cell piece = board[x][y];
    int written = 0;
    int any = 0;

    for (int d = 0; d < 4; d++) {
        int dx = dirs[d][0], dy = dirs[d][1];

        if (piece == WHITE_CH || piece == BLACK_CH) {
            int ex = x + dx, ey = y + dy;
            int lx = x + 2 * dx, ly = y + 2 * dy;

            if (!in_bounds(lx, ly))                    continue;
            if (!is_enemy(board[ex][ey], player))      continue;
            if (board[lx][ly] != EMPTY)                continue;

            State_cell saved_e = board[ex][ey];
            board[ex][ey] = EMPTY;
            board[x][y] = EMPTY;
            board[lx][ly] = piece;

            path[depth] = (Move){ x, y, lx, ly };

            int sub = find_jumps(board, player, lx, ly,
                path, depth + 1,
                out + written, out_left - written);
            if (sub == 0) {
                int need = (depth + 1) + 1;
                if (out_left - written >= need) {
                    memcpy(out + written, path, (depth + 1) * sizeof(Move));
                    written += depth + 1;
                    out[written].from_x = CHAIN_SENTINEL;
                    written++;
                }
            }
            else {
                written += sub;
            }
            any = 1;

            board[lx][ly] = EMPTY;
            board[x][y] = piece;
            board[ex][ey] = saved_e;

        }
        else {
            int ex = x + dx, ey = y + dy;
            while (in_bounds(ex, ey) && board[ex][ey] == EMPTY) {
                ex += dx; ey += dy;
            }
            if (!in_bounds(ex, ey))               continue;
            if (!is_enemy(board[ex][ey], player)) continue;

            State_cell saved_e = board[ex][ey];
            board[ex][ey] = EMPTY;

            // Приземляемся на любую клетку за врагом
            int lx = ex + dx, ly = ey + dy;
            while (in_bounds(lx, ly) && board[lx][ly] == EMPTY) {
                board[x][y] = EMPTY;
                board[lx][ly] = piece;

                path[depth] = (Move){ x, y, lx, ly };

                int sub = find_jumps(board, player, lx, ly,
                    path, depth + 1,
                    out + written, out_left - written);
                if (sub == 0) {
                    int need = (depth + 1) + 1;
                    if (out_left - written >= need) {
                        memcpy(out + written, path, (depth + 1) * sizeof(Move));
                        written += depth + 1;
                        out[written].from_x = CHAIN_SENTINEL;
                        written++;
                    }
                }
                else {
                    written += sub;
                }
                any = 1;

                board[lx][ly] = EMPTY;
                board[x][y] = piece;

                lx += dx; ly += dy;
            }

            board[ex][ey] = saved_e;
        }
    }

    (void)any;
    return written;
}

int get_valid_moves(Game_state* game, Move* moves, int max_moves) {
    Move path[MAX_CHAIN];
    int total = 0;
    static const int dirs[4][2] = { {-1,-1},{-1,1},{1,-1},{1,1} };

    for (int i = 0; i < BOARD_SIZE && total < max_moves; i++) {
        for (int j = (i + 1) % 2; j < BOARD_SIZE && total < max_moves; j += 2) {
            State_cell piece = game->board[i][j];
            if (!is_own(piece, game->current_player)) continue;

            int has_enemy = 0;
            if (piece == WHITE_CH || piece == BLACK_CH) {
                for (int d = 0; d < 4; d++) {
                    int ex = i + dirs[d][0];
                    int ey = j + dirs[d][1];
                    if (in_bounds(ex, ey) && is_enemy(game->board[ex][ey], game->current_player)) {
                        has_enemy = 1;
                        break;
                    }
                }
            }
            else {
                for (int d = 0; d < 4 && !has_enemy; d++) {
                    int ex = i + dirs[d][0];
                    int ey = j + dirs[d][1];
                    while (in_bounds(ex, ey)) {
                        State_cell cell = game->board[ex][ey];
                        if (cell != EMPTY) {
                            if (is_enemy(cell, game->current_player)) {
                                // Проверяем, есть ли место для приземления
                                int lx = ex + dirs[d][0];
                                int ly = ey + dirs[d][1];
                                if (in_bounds(lx, ly) && game->board[lx][ly] == EMPTY) {
                                    has_enemy = 1;
                                }
                            }
                            break;
                        }
                        ex += dirs[d][0];
                        ey += dirs[d][1];
                    }
                }
            }
            if (!has_enemy) continue;

            total += find_jumps(game->board, game->current_player, i, j,
                path, 0,
                moves + total, max_moves - total);
        }
    }

    if (total > 0) return total;

    // Обычные ходы — тоже только по тёмным клеткам
    for (int i = 0; i < BOARD_SIZE && total < max_moves; i++) {
        for (int j = (i + 1) % 2; j < BOARD_SIZE && total < max_moves; j += 2) {
            State_cell cell = game->board[i][j];
            if (!is_own(cell, game->current_player)) continue;

            for (int d = 0; d < 4; d++) {
                int dx = dirs[d][0], dy = dirs[d][1];

                if (cell == WHITE_CH && dx != -1) continue;
                if (cell == BLACK_CH && dx != 1)  continue;

                if (cell == WHITE_CH || cell == BLACK_CH) {
                    int nx = i + dx, ny = j + dy;
                    if (in_bounds(nx, ny) && game->board[nx][ny] == EMPTY)
                        if (total < max_moves)
                            moves[total++] = (Move){ i, j, nx, ny };
                }
                else {
                    int nx = i + dx, ny = j + dy;
                    while (in_bounds(nx, ny) && game->board[nx][ny] == EMPTY) {
                        if (total < max_moves)
                            moves[total++] = (Move){ i, j, nx, ny };
                        nx += dx; ny += dy;
                    }
                }
            }
        }
    }

    return total;
}


static inline int move_distance(Move m) {
    int d = (int)m.to_x - (int)m.from_x;
    return d < 0 ? -d : d;
}

void sort_moves(Game_state* game, Move* moves, int move_count) {
    (void)game;
    if (move_count <= 1) return;

    int has_chains = 0;
    for (int k = 0; k < move_count; k++) {
        if (moves[k].from_x == CHAIN_SENTINEL) { has_chains = 1; break; }
    }

    if (has_chains) {
        int blocks_start[MAX_MOVES];
        int blocks_len[MAX_MOVES];
        int nblocks = 0;

        int i = 0;
        while (i < move_count) {
            while (i < move_count && moves[i].from_x == CHAIN_SENTINEL) i++;
            if (i >= move_count) break;
            int start = i;
            int len = 0;
            while (i < move_count && moves[i].from_x != CHAIN_SENTINEL) { i++; len++; }
            blocks_start[nblocks] = start;
            blocks_len[nblocks] = len;
            nblocks++;
        }

        for (int a = 0; a < nblocks - 1; a++) {
            for (int b = 0; b < nblocks - 1 - a; b++) {
                if (blocks_len[b] < blocks_len[b + 1]) {
                    int ts = blocks_start[b]; blocks_start[b] = blocks_start[b + 1]; blocks_start[b + 1] = ts;
                    int tl = blocks_len[b];   blocks_len[b] = blocks_len[b + 1];   blocks_len[b + 1] = tl;
                }
            }
        }

        Move tmp[MAX_MOVES];
        int out = 0;
        for (int b = 0; b < nblocks; b++) {
            int s = blocks_start[b];
            int l = blocks_len[b];
            for (int c = 0; c < l; c++) tmp[out++] = moves[s + c];
            tmp[out].from_x = CHAIN_SENTINEL;
            tmp[out].from_y = 0;
            tmp[out].to_x = 0;
            tmp[out].to_y = 0;
            out++;
        }
        for (int k = 0; k < out; k++) moves[k] = tmp[k];
        return;
    }

    
    int left = 0;
    for (int k = 0; k < move_count; k++) {
        if (move_distance(moves[k]) > 1) {
            if (k != left) {
                Move t = moves[k]; moves[k] = moves[left]; moves[left] = t;
            }
            left++;
        }
    }
}

// ==================== ПРИМЕНЕНИЕ ХОДА ====================

static void apply_step(Game_state* game, Move m) {
    int fx = m.from_x, fy = m.from_y;
    int tx = m.to_x, ty = m.to_y;
    int dx = (tx > fx) ? 1 : -1;
    int dy = (ty > fy) ? 1 : -1;
    int dist = (tx - fx) * dx;

    State_cell piece = game->board[fx][fy];
    game->board[tx][ty] = piece;
    game->board[fx][fy] = EMPTY;

    if (dist == 2) {
        game->board[fx + dx][fy + dy] = EMPTY;
    }
    else if (dist > 2) {
        int cx = fx + dx, cy = fy + dy;
        while (cx != tx || cy != ty) {
            if (game->board[cx][cy] != EMPTY) {
                game->board[cx][cy] = EMPTY;
                break;
            }
            cx += dx; cy += dy;
        }
    }
}

static void promote(Game_state* game, int x, int y) {
    if (game->board[x][y] == WHITE_CH && x == 0)
        game->board[x][y] = WHITE_QUEEN;
    if (game->board[x][y] == BLACK_CH && x == BOARD_SIZE - 1)
        game->board[x][y] = BLACK_QUEEN;
}

void do_move(Game_state* game, Move* chain, int len) {
    for (int i = 0; i < len; i++)
        apply_step(game, chain[i]);
    promote(game, chain[len - 1].to_x, chain[len - 1].to_y);
    game->current_player = (game->current_player == PLAYER_WHITE)
        ? PLAYER_BLACK : PLAYER_WHITE;
}

int check_winner(Game_state* game) {
    int w = 0, b = 0;
    for (int i = 0; i < BOARD_SIZE; i++)
        for (int j = 0; j < BOARD_SIZE; j++) {
            State_cell c = game->board[i][j];
            if (c == WHITE_CH || c == WHITE_QUEEN) w++;
            if (c == BLACK_CH || c == BLACK_QUEEN) b++;
        }
    if (w == 0) return -1;
    if (b == 0) return  1;

    // ОПТИМИЗАЦИЯ: вместо полной генерации ходов — проверка до первого хода
    if (!has_any_move(game))
        return (game->current_player == PLAYER_WHITE) ? -1 : 1;

    return 0;
}
    // ==================== ЕСТЬ ЛИ ХОТЯ БЫ ОДИН ХОД ====================
    // Условия те же, что в get_valid_moves: ход есть, если есть взятие
    // или обычный ход на соседнюю клетку.
    int has_any_move(Game_state* game){
        static const int dirs[4][2] = { {-1,-1},{-1,1},{1,-1},{1,1} };
        Player p = game->current_player;

        for (int i = 0; i < BOARD_SIZE; i++) {
            for (int j = (i + 1) % 2; j < BOARD_SIZE; j += 2) {
                State_cell piece = game->board[i][j];
                if (!is_own(piece, p)) continue;
                int is_man = (piece == WHITE_CH || piece == BLACK_CH);

                for (int d = 0; d < 4; d++) {
                    int dx = dirs[d][0], dy = dirs[d][1];
                    int nx = i + dx, ny = j + dy;
                    if (!in_bounds(nx, ny)) continue;

                    if (game->board[nx][ny] == EMPTY) {
                        // обычный ход: шашка — только вперёд, дамка — в любую сторону
                        if (!is_man) return 1;
                        if (piece == WHITE_CH && dx == -1) return 1;
                        if (piece == BLACK_CH && dx == 1)  return 1;
                    }
                    if (is_man) {
                        // взятие шашкой (в любую сторону): враг рядом, за ним пусто
                        if (is_enemy(game->board[nx][ny], p) && in_bounds(nx + dx, ny + dy) &&
                            game->board[nx + dx][ny + dy] == EMPTY)
                            return 1;
                    }
                    else {
                        // взятие дамкой: первая фигура на диагонали — враг, за ним пусто
                        int ex = nx, ey = ny;
                        while (in_bounds(ex, ey) && game->board[ex][ey] == EMPTY) {
                            ex += dx; ey += dy;
                        }
                        if (in_bounds(ex, ey) && is_enemy(game->board[ex][ey], p) &&
                            in_bounds(ex + dx, ey + dy) && game->board[ex + dx][ey + dy] == EMPTY)
                            return 1;
                    }
                }
            }
        }
        return 0;
    }
