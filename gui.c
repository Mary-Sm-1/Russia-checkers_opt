#define _CRT_SECURE_NO_WARNINGS
#include "gui.h"
#include "gui_menu.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "utils.h"

// ════════════════════════════════════════════════════════════════
//  Динамическое центрирование доски
// ════════════════════════════════════════════════════════════════

// Запас пикселей для подписей клеток (a-h, 1-8)
#define LABEL_MARGIN 20

static void get_board_origin(GUI_State* gui, int* ox, int* oy) {
    int w, h;
    SDL_GetWindowSize(gui->window, &w, &h);
    int board_px = BOARD_SIZE * CELL_SIZE;
    // Учитываем место для подписей слева и снизу
    *ox = (w - board_px) / 2 + LABEL_MARGIN / 2;
    *oy = (h - board_px) / 2 - 40;
    if (*oy < LABEL_MARGIN + 5) *oy = LABEL_MARGIN + 5;
}

// Конвертация игровых координат → экранные (с учётом переворота доски)
static void game_to_screen(GUI_State* gui, int row, int col, int* sx, int* sy) {
    int ox, oy;
    get_board_origin(gui, &ox, &oy);
    int dr = gui->board_flipped ? (BOARD_SIZE - 1 - row) : row;
    int dc = gui->board_flipped ? (BOARD_SIZE - 1 - col) : col;
    *sx = ox + dc * CELL_SIZE + CELL_SIZE / 2;
    *sy = oy + dr * CELL_SIZE + CELL_SIZE / 2;
}

// Конвертация экранных координат → игровые
static void screen_to_game(GUI_State* gui, int mx, int my, int* row, int* col) {
    int ox, oy;
    get_board_origin(gui, &ox, &oy);
    int dr = (my - oy) / CELL_SIZE;
    int dc = (mx - ox) / CELL_SIZE;
    if (dr < 0 || dr >= BOARD_SIZE || dc < 0 || dc >= BOARD_SIZE) {
        *row = -1; *col = -1; return;
    }
    *row = gui->board_flipped ? (BOARD_SIZE - 1 - dr) : dr;
    *col = gui->board_flipped ? (BOARD_SIZE - 1 - dc) : dc;
}

static void cell_center_dyn(GUI_State* gui, int row, int col, float* px, float* py) {
    int ix, iy;
    game_to_screen(gui, row, col, &ix, &iy);
    *px = (float)ix; *py = (float)iy;
}

// ════════════════════════════════════════════════════════════════
//  Логи и рекорды
// ════════════════════════════════════════════════════════════════

void save_game_log(GUI_State* gui) {
    FILE* f = fopen("games.log", "w");
    if (!f) return;
    fprintf(f, "===== GAME HISTORY LOG =====\n");
    fprintf(f, "Date       Time     Mode         Winner          Moves  Duration\n");
    fprintf(f, "----------------------------------------------------------------\n");
    for (int i = 0; i < gui->game_log_count; i++)
        fprintf(f, "%s  %s  %-12s %-15s %5d  %3ds\n",
            gui->game_log[i].date, gui->game_log[i].time,
            gui->game_log[i].mode, gui->game_log[i].winner,
            gui->game_log[i].moves_count, gui->game_log[i].game_duration_sec);
    fclose(f);
}

void load_game_log(GUI_State* gui) {
    FILE* f = fopen("games.log", "r");
    if (!f) { gui->game_log_count = 0; return; }
    char line[512];
    gui->game_log_count = 0;
    fgets(line, sizeof(line), f);
    fgets(line, sizeof(line), f);
    fgets(line, sizeof(line), f);
    while (gui->game_log_count < 1000 && fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = 0;
        char date[20], tm[10], mode[20], winner[20];
        int moves, dur;
        if (sscanf(line, "%19s %9s %19s %19s %d %ds",
                date, tm, mode, winner, &moves, &dur) == 6) {
            strcpy(gui->game_log[gui->game_log_count].date, date);
            strcpy(gui->game_log[gui->game_log_count].time, tm);
            strcpy(gui->game_log[gui->game_log_count].mode, mode);
            strcpy(gui->game_log[gui->game_log_count].winner, winner);
            gui->game_log[gui->game_log_count].moves_count = moves;
            gui->game_log[gui->game_log_count].game_duration_sec = dur;
            gui->game_log_count++;
        }
    }
    fclose(f);
}

void log_game_result(GUI_State* gui, const char* winner_name) {
    if (gui->game_log_count >= 1000) {
        for (int i = 0; i < 999; i++) gui->game_log[i] = gui->game_log[i+1];
        gui->game_log_count = 999;
    }
    time_t now = time(NULL);
    struct tm* ti = localtime(&now);
    strftime(gui->game_log[gui->game_log_count].date, 20, "%Y-%m-%d", ti);
    strftime(gui->game_log[gui->game_log_count].time, 10, "%H:%M:%S", ti);
    switch (gui->mode) {
        case GUI_MODE_PVP: strcpy(gui->game_log[gui->game_log_count].mode, "PvP"); break;
        case GUI_MODE_PVA: strcpy(gui->game_log[gui->game_log_count].mode, "PvE"); break;
        case GUI_MODE_AVA: strcpy(gui->game_log[gui->game_log_count].mode, "EvE"); break;
    }
    strcpy(gui->game_log[gui->game_log_count].winner, winner_name);
    gui->game_log[gui->game_log_count].moves_count = gui->current_game_moves;
    gui->game_log[gui->game_log_count].game_duration_sec =
        (SDL_GetTicks() - gui->game_start_time) / 1000;
    gui->game_log_count++;
    save_game_log(gui);
}

void records_load(GUI_State* gui) {
    FILE* f = fopen("records.txt", "r");
    if (!f) { gui->record_count = 0; return; }
    gui->record_count = 0;
    while (gui->record_count < 100 &&
           fscanf(f, "%31s %d %d %d %19s\n",
               gui->records[gui->record_count].player_name,
               &gui->records[gui->record_count].score,
               &gui->records[gui->record_count].wins,
               &gui->records[gui->record_count].losses,
               gui->records[gui->record_count].date) == 5)
        gui->record_count++;
    fclose(f);
}

void records_save(GUI_State* gui) {
    FILE* f = fopen("records.txt", "w");
    if (!f) return;
    for (int i = 0; i < gui->record_count; i++)
        fprintf(f, "%s %d %d %d %s\n",
            gui->records[i].player_name, gui->records[i].score,
            gui->records[i].wins, gui->records[i].losses, gui->records[i].date);
    fclose(f);
}

void record_add(GUI_State* gui, const char* name, int score, int wins, int losses) {
    int found = -1;
    for (int i = 0; i < gui->record_count; i++)
        if (strcmp(gui->records[i].player_name, name) == 0) { found = i; break; }
    time_t t = time(NULL); struct tm* tm2 = localtime(&t);
    char ds[64];
    sprintf(ds, "%02d.%02d.%04d", tm2->tm_mday, tm2->tm_mon+1, tm2->tm_year+1900);
    if (found != -1) {
        gui->records[found].score += score;
        gui->records[found].wins  += wins;
        gui->records[found].losses += losses;
        strcpy(gui->records[found].date, ds);
    } else if (gui->record_count < 100) {
        strcpy(gui->records[gui->record_count].player_name, name);
        gui->records[gui->record_count].score = score;
        gui->records[gui->record_count].wins  = wins;
        gui->records[gui->record_count].losses = losses;
        strcpy(gui->records[gui->record_count].date, ds);
        gui->record_count++;
    }
    for (int i = 0; i < gui->record_count-1; i++)
        for (int j = i+1; j < gui->record_count; j++)
            if (gui->records[i].score < gui->records[j].score) {
                Record tmp = gui->records[i];
                gui->records[i] = gui->records[j];
                gui->records[j] = tmp;
            }
    if (gui->record_count > 50) gui->record_count = 50;
    records_save(gui);
}

// ════════════════════════════════════════════════════════════════
//  Графические примитивы
// ════════════════════════════════════════════════════════════════

static void draw_filled_circle(SDL_Renderer* r, int cx, int cy, int radius) {
    if (radius <= 0) return;
    for (int dy = -radius; dy <= radius; dy++) {
        int dx = (int)sqrt((double)(radius*radius - dy*dy));
        SDL_RenderDrawLine(r, cx-dx, cy+dy, cx+dx, cy+dy);
    }
}

static void draw_circle_ring(SDL_Renderer* r, int cx, int cy, int radius, int t) {
    for (int i = 0; i < t; i++) {
        int ri = radius - i;
        if (ri <= 0) break;
        for (int dy = -ri; dy <= ri; dy++) {
            int dx = (int)sqrt((double)(ri*ri - dy*dy));
            SDL_RenderDrawPoint(r, cx-dx, cy+dy);
            SDL_RenderDrawPoint(r, cx+dx, cy+dy);
        }
    }
}

static void draw_piece_at(SDL_Renderer* r, State_cell type,
                           int cx, int cy, int radius, Uint8 alpha) {
    SDL_SetRenderDrawColor(r, 0, 0, 0, (Uint8)(80 * alpha / 255));
    draw_filled_circle(r, cx+3, cy+3, radius);
    if (type == WHITE_CH || type == WHITE_QUEEN)
        SDL_SetRenderDrawColor(r, 240, 240, 240, alpha);
    else
        SDL_SetRenderDrawColor(r, 30, 30, 30, alpha);
    draw_filled_circle(r, cx, cy, radius);
    if (type == WHITE_CH || type == WHITE_QUEEN)
        SDL_SetRenderDrawColor(r, 180, 180, 180, alpha);
    else
        SDL_SetRenderDrawColor(r, 80, 80, 80, alpha);
    draw_circle_ring(r, cx, cy, radius, 2);
    if (type == WHITE_QUEEN || type == BLACK_QUEEN) {
        SDL_SetRenderDrawColor(r, 255, 200, 0, alpha);
        draw_circle_ring(r, cx, cy, radius-6, 3);
        draw_filled_circle(r, cx, cy, 6);
    }
}

// ════════════════════════════════════════════════════════════════
//  Работа с ходами
// ════════════════════════════════════════════════════════════════

void coord_to_chess(int row, int col, char* out) {
    sprintf(out, "%c%d", 'a'+col, 8-row);
}

void refresh_moves(GUI_State* gui) {
    gui->move_count = get_valid_moves(&gui->game, gui->moves, MAX_MOVES);
    gui->sel_row = -1; gui->sel_col = -1; gui->hint_count = 0;
}

static int has_chains(GUI_State* gui) {
    for (int k = 0; k < gui->move_count; k++)
        if (gui->moves[k].from_x == CHAIN_SENTINEL) return 1;
    return 0;
}

static int count_options(GUI_State* gui) {
    if (has_chains(gui)) {
        int n = 0;
        for (int k = 0; k < gui->move_count; k++)
            if (gui->moves[k].from_x == CHAIN_SENTINEL) n++;
        return n;
    }
    return gui->move_count;
}

static int get_chain(GUI_State* gui, int idx, Move* out) {
    if (!has_chains(gui)) {
        if (idx < 0 || idx >= gui->move_count) return -1;
        out[0] = gui->moves[idx]; return 1;
    }
    int chain_num = 0, i = 0;
    while (i < gui->move_count) {
        int start = i, len = 0;
        while (i < gui->move_count && gui->moves[i].from_x != CHAIN_SENTINEL) { i++; len++; }
        if (i < gui->move_count) i++;
        if (chain_num == idx) { memcpy(out, gui->moves+start, len*sizeof(Move)); return len; }
        chain_num++;
    }
    return -1;
}

static void compute_hints(GUI_State* gui) {
    gui->hint_count = 0;
    int sr = gui->sel_row, sc = gui->sel_col;
    if (sr < 0) return;
    int n = count_options(gui);
    Move tmp[MAX_CHAIN];
    for (int idx = 0; idx < n; idx++) {
        int len = get_chain(gui, idx, tmp);
        if (len <= 0) continue;
        if (tmp[0].from_x != sr || tmp[0].from_y != sc) continue;
        gui->hint_rows[gui->hint_count]      = tmp[len-1].to_x;
        gui->hint_cols[gui->hint_count]      = tmp[len-1].to_y;
        gui->hint_chain_idx[gui->hint_count] = idx;
        gui->hint_count++;
    }
}

// ════════════════════════════════════════════════════════════════
//  Анимация
// ════════════════════════════════════════════════════════════════

static int find_captured(Game_state* b, Move m, int* cr, int* cc) {
    int fx = m.from_x, fy = m.from_y, tx = m.to_x, ty = m.to_y;
    int dx = (tx>fx)?1:-1, dy = (ty>fy)?1:-1;
    int dist = (tx-fx)*dx;
    if (dist < 2) return 0;
    int cx = fx+dx, cy = fy+dy;
    while (cx != tx || cy != ty) {
        if (b->board[cx][cy] != EMPTY) { *cr=cx; *cc=cy; return 1; }
        cx += dx; cy += dy;
    }
    return 0;
}

static void anim_start(GUI_State* gui, Move* chain, int len, int is_ai) {
    Anim* a = &gui->anim;
    memset(a, 0, sizeof(*a));
    memcpy(a->chain, chain, len * sizeof(Move));
    a->chain_len = len;
    a->is_ai     = is_ai;
    a->phase     = ANIM_MOVING;
    a->phase_start = SDL_GetTicks();
    a->piece_type  = gui->game.board[chain[0].from_x][chain[0].from_y];
    cell_center_dyn(gui, chain[0].from_x, chain[0].from_y, &a->from_px, &a->from_py);
    cell_center_dyn(gui, chain[0].to_x,   chain[0].to_y,   &a->to_px,   &a->to_py);
    a->cur_px = a->from_px; a->cur_py = a->from_py;

    a->captured_count = 0;
    Game_state tmp = gui->game;
    for (int s = 0; s < len; s++) {
        int cr, cc;
        if (find_captured(&tmp, chain[s], &cr, &cc)) {
            a->captured[a->captured_count].row   = cr;
            a->captured[a->captured_count].col   = cc;
            a->captured[a->captured_count].type  = tmp.board[cr][cc];
            a->captured[a->captured_count].alpha = 1.0f;
            a->captured_count++;
        }
        int fx=chain[s].from_x, fy=chain[s].from_y;
        int tx=chain[s].to_x,   ty=chain[s].to_y;
        int ddx=(tx>fx)?1:-1, ddy=(ty>fy)?1:-1;
        int dist=(tx-fx)*ddx;
        tmp.board[tx][ty] = tmp.board[fx][fy];
        tmp.board[fx][fy] = EMPTY;
        if (dist >= 2) {
            int cx=fx+ddx, cy=fy+ddy;
            while (cx!=tx||cy!=ty) {
                if (tmp.board[cx][cy]!=EMPTY){tmp.board[cx][cy]=EMPTY;break;}
                cx+=ddx; cy+=ddy;
            }
        }
    }
}

// Была ли в этом шаге реальная съедёнка?
static int step_has_capture(Anim* a, int step_idx) {
    // Прыжок если расстояние >= 2
    int fx = a->chain[step_idx].from_x, tx = a->chain[step_idx].to_x;
    int dist = (tx > fx) ? (tx - fx) : (fx - tx);
    return dist >= 2;
}

static int anim_update(GUI_State* gui) {
    Anim* a = &gui->anim;
    if (a->phase == ANIM_NONE) return 1;
    Uint32 now = SDL_GetTicks();
    Uint32 elapsed = now - a->phase_start;

    if (a->phase == ANIM_MOVING) {
        float t = (float)elapsed / ANIM_STEP_MS;
        if (t > 1.0f) t = 1.0f;
        float smooth = 1.0f - (1.0f-t)*(1.0f-t);
        a->cur_px = a->from_px + (a->to_px - a->from_px) * smooth;
        a->cur_py = a->from_py + (a->to_py - a->from_py) * smooth;

        if (elapsed >= ANIM_STEP_MS) {
            // Применяем шаг к доске
            int fx=a->chain[a->step].from_x, fy=a->chain[a->step].from_y;
            int tx=a->chain[a->step].to_x,   ty=a->chain[a->step].to_y;
            int ddx=(tx>fx)?1:-1, ddy=(ty>fy)?1:-1;
            int dist=(tx-fx)*ddx;
            gui->game.board[tx][ty] = gui->game.board[fx][fy];
            gui->game.board[fx][fy] = EMPTY;
            if (dist >= 2) {
                int cx=fx+ddx, cy=fy+ddy;
                while (cx!=tx||cy!=ty) {
                    if (gui->game.board[cx][cy]!=EMPTY){gui->game.board[cx][cy]=EMPTY;break;}
                    cx+=ddx; cy+=ddy;
                }
            }
            a->step++;
            if (a->step < a->chain_len) {
                // Если было взятие — фаза таяния, иначе сразу следующий шаг движения
                if (step_has_capture(a, a->step - 1)) {
                    a->phase       = ANIM_FADING;
                    a->phase_start = now;
                } else {
                    cell_center_dyn(gui, a->chain[a->step].from_x, a->chain[a->step].from_y,
                                    &a->from_px, &a->from_py);
                    cell_center_dyn(gui, a->chain[a->step].to_x,   a->chain[a->step].to_y,
                                    &a->to_px,   &a->to_py);
                    a->cur_px = a->from_px; a->cur_py = a->from_py;
                    a->phase_start = now;
                }
            } else {
                a->phase = ANIM_NONE; return 1;
            }
        }
    } else if (a->phase == ANIM_FADING) {
        float t = (float)elapsed / ANIM_FADE_MS;
        if (t > 1.0f) t = 1.0f;
        for (int i = 0; i < a->captured_count; i++)
            a->captured[i].alpha = 1.0f - t;
        if (elapsed >= ANIM_FADE_MS) {
            int s = a->step;
            cell_center_dyn(gui, a->chain[s].from_x, a->chain[s].from_y,
                            &a->from_px, &a->from_py);
            cell_center_dyn(gui, a->chain[s].to_x,   a->chain[s].to_y,
                            &a->to_px,   &a->to_py);
            a->cur_px = a->from_px; a->cur_py = a->from_py;
            a->phase     = ANIM_MOVING;
            a->phase_start = now;
        }
    }
    return 0;
}

// ════════════════════════════════════════════════════════════════
//  Ничья и конец игры
// ════════════════════════════════════════════════════════════════

// Проверяем ничью по правилу N ходов без взятия
static int check_draw(GUI_State* gui) {
    return (gui->no_capture_count >= DRAW_NO_CAPTURE_LIMIT);
}

static void show_result(GUI_State* gui, int winner) {
    gui->game_over = 1;
    gui->winner    = winner;
    gui->is_draw   = (winner == 0);

    const char* wn;
    if (winner == 0)       wn = "DRAW";
    else if (winner == 1)  wn = "WHITE";
    else                   wn = "BLACK";

    if (winner == 0) {
        snprintf(gui->popup_text, sizeof(gui->popup_text), "DRAW!");
        snprintf(gui->status, sizeof(gui->status), "Draw after %d moves without capture",
                 DRAW_NO_CAPTURE_LIMIT);
    } else {
        snprintf(gui->popup_text, sizeof(gui->popup_text), "%s WINS!", wn);
        snprintf(gui->status, sizeof(gui->status), "%s WINS!", wn);
    }

    log_game_result(gui, wn);

    // Рекорды
    char pn[32];
    if (gui->mode == GUI_MODE_PVP) {
        strcpy(pn, gui->current_player[0] ? gui->current_player : "Player");
        if (winner != 0) record_add(gui, pn, 5, 1, 0);
    } else if (gui->mode == GUI_MODE_PVA) {
        int player_won = (winner == 1 && gui->player_is_white) ||
                         (winner == -1 && !gui->player_is_white);
        strcpy(pn, gui->current_player[0] ? gui->current_player : "Player");
        if (player_won)       record_add(gui, pn, 10, 1, 0);
        else if (winner != 0) record_add(gui, pn, 0, 0, 1);
    } else { // AVA
        if (winner == 1)       { record_add(gui,"AI_White",1,1,0); record_add(gui,"AI_Black",0,0,1); }
        else if (winner == -1) { record_add(gui,"AI_Black",1,1,0); record_add(gui,"AI_White",0,0,1); }
    }

    gui->app_state        = GUI_STATE_POPUP;
    gui->popup_start_time = SDL_GetTicks();
    gui->popup_duration   = 10000;
}

// ════════════════════════════════════════════════════════════════
//  После завершения анимации
// ════════════════════════════════════════════════════════════════

static void finish_move(GUI_State* gui) {
    Anim* a = &gui->anim;

    // Было ли взятие в этом ходу?
    int had_capture = 0;
    for (int s = 0; s < a->chain_len; s++) {
        int dist = a->chain[s].to_x - a->chain[s].from_x;
        if (dist < 0) dist = -dist;
        if (dist >= 2) { had_capture = 1; break; }
    }

    // Счётчик ничьей
    if (had_capture)
        gui->no_capture_count = 0;
    else
        gui->no_capture_count++;

    // Превращение в дамку
    int lr = a->chain[a->chain_len-1].to_x;
    int lc = a->chain[a->chain_len-1].to_y;
    State_cell* p = &gui->game.board[lr][lc];
    if (*p == WHITE_CH && lr == 0)            *p = WHITE_QUEEN;
    if (*p == BLACK_CH && lr == BOARD_SIZE-1) *p = BLACK_QUEEN;

    // Смена хода
    gui->game.current_player = (gui->game.current_player == PLAYER_WHITE)
                               ? PLAYER_BLACK : PLAYER_WHITE;
    gui->current_game_moves++;

    // Ничья?
    if (check_draw(gui)) {
        show_result(gui, 0);
        return;
    }

    // Победитель?
    int w = check_winner(&gui->game);
    if (w != 0) {
        show_result(gui, w);
        return;
    }
    refresh_moves(gui);
}

// ════════════════════════════════════════════════════════════════
//  Рисование доски с подписями клеток
// ════════════════════════════════════════════════════════════════

static void draw_board(GUI_State* gui) {
    SDL_Renderer* r = gui->renderer;
    int ox, oy;
    get_board_origin(gui, &ox, &oy);

    for (int dr = 0; dr < BOARD_SIZE; dr++) {
        for (int dc = 0; dc < BOARD_SIZE; dc++) {
            // Реальные игровые координаты
            int rr = gui->board_flipped ? (BOARD_SIZE-1-dr) : dr;
            int rc = gui->board_flipped ? (BOARD_SIZE-1-dc) : dc;

            SDL_Rect rect = { ox + dc*CELL_SIZE, oy + dr*CELL_SIZE, CELL_SIZE, CELL_SIZE };

            // Цвет клетки (по реальным координатам для корректного чередования)
            if ((rr + rc) % 2 == 0)
                SDL_SetRenderDrawColor(r, COLOR_LIGHT_CELL);
            else
                SDL_SetRenderDrawColor(r, COLOR_DARK_CELL);
            SDL_RenderFillRect(r, &rect);

            // Выделение
            if (gui->sel_row == rr && gui->sel_col == rc) {
                SDL_SetRenderDrawColor(r, COLOR_SELECTED);
                SDL_RenderFillRect(r, &rect);
            }

            // Подсказки
            for (int h = 0; h < gui->hint_count; h++) {
                if (gui->hint_rows[h] == rr && gui->hint_cols[h] == rc) {
                    SDL_SetRenderDrawColor(r, COLOR_HINT);
                    SDL_RenderFillRect(r, &rect);
                    SDL_SetRenderDrawColor(r, 100, 180, 50, 255);
                    int px = ox + dc*CELL_SIZE + CELL_SIZE/2;
                    int py = oy + dr*CELL_SIZE + CELL_SIZE/2;
                    draw_filled_circle(r, px, py, 12);
                    break;
                }
            }
        }
    }

    // ── Подписи клеток ──────────────────────────────────────────
    if (!gui->font_small) return;
    SDL_Color label_color = { COLOR_LABEL };

    for (int dc = 0; dc < BOARD_SIZE; dc++) {
        // Буква столбца (a-h) — снизу доски
        int rc = gui->board_flipped ? (BOARD_SIZE-1-dc) : dc;
        char col_label[3];
        sprintf(col_label, "%c", 'a' + rc);

        SDL_Surface* s = TTF_RenderUTF8_Blended(gui->font_small, col_label, label_color);
        if (s) {
            SDL_Texture* t = SDL_CreateTextureFromSurface(r, s);
            int lx = ox + dc*CELL_SIZE + CELL_SIZE/2 - s->w/2;
            int ly = oy + BOARD_SIZE*CELL_SIZE + 3;
            SDL_Rect dst = { lx, ly, s->w, s->h };
            SDL_RenderCopy(r, t, NULL, &dst);
            SDL_DestroyTexture(t); SDL_FreeSurface(s);
        }
    }

    for (int dr = 0; dr < BOARD_SIZE; dr++) {
        // Цифра ряда (1-8) — слева доски
        int rr = gui->board_flipped ? (BOARD_SIZE-1-dr) : dr;
        char row_label[3];
        sprintf(row_label, "%d", 8 - rr);  // ряд 0 = "8", ряд 7 = "1"

        SDL_Surface* s = TTF_RenderUTF8_Blended(gui->font_small, row_label, label_color);
        if (s) {
            SDL_Texture* t = SDL_CreateTextureFromSurface(r, s);
            int lx = ox - s->w - 3;
            int ly = oy + dr*CELL_SIZE + CELL_SIZE/2 - s->h/2;
            SDL_Rect dst = { lx, ly, s->w, s->h };
            SDL_RenderCopy(r, t, NULL, &dst);
            SDL_DestroyTexture(t); SDL_FreeSurface(s);
        }
    }
}

static void draw_pieces(GUI_State* gui) {
    SDL_Renderer* r = gui->renderer;
    int radius = CELL_SIZE/2 - 8;
    Anim* a = &gui->anim;

    for (int rr = 0; rr < BOARD_SIZE; rr++) {
        for (int rc = 0; rc < BOARD_SIZE; rc++) {
            State_cell cell = gui->game.board[rr][rc];
            if (cell == EMPTY) continue;
            // Пропускаем движущуюся шашку
            if (a->phase == ANIM_MOVING && a->step == 0 &&
                rr == a->chain[0].from_x && rc == a->chain[0].from_y) continue;
            int px, py;
            game_to_screen(gui, rr, rc, &px, &py);
            draw_piece_at(r, cell, px, py, radius, 255);
        }
    }

    // Затухающие побитые шашки
    if (a->phase == ANIM_FADING) {
        for (int i = 0; i < a->captured_count; i++) {
            Uint8 alpha = (Uint8)(a->captured[i].alpha * 255);
            if (alpha == 0) continue;
            int px, py;
            game_to_screen(gui, a->captured[i].row, a->captured[i].col, &px, &py);
            draw_piece_at(r, a->captured[i].type, px, py, radius, alpha);
        }
    }

    // Летящая шашка
    if (a->phase == ANIM_MOVING)
        draw_piece_at(r, a->piece_type, (int)a->cur_px, (int)a->cur_py, radius+3, 255);
}

static void draw_status_panel(GUI_State* gui) {
    SDL_Renderer* r = gui->renderer;
    int ox, oy;
    get_board_origin(gui, &ox, &oy);
    int w, h;
    SDL_GetWindowSize(gui->window, &w, &h);

    int board_px = BOARD_SIZE * CELL_SIZE;
    int panel_y  = oy + board_px + LABEL_MARGIN + 4;
    int panel_h  = h - panel_y;
    if (panel_h < 10) return;

    SDL_Rect panel = { ox, panel_y, board_px, panel_h };
    SDL_SetRenderDrawColor(r, COLOR_PANEL_BG);
    SDL_RenderFillRect(r, &panel);

    if (!gui->font) return;

    SDL_Color cw = {255,255,255,255};
    SDL_Color cs = {COLOR_TEXT_STATUS};

    const char* turn_str;
    if (gui->game_over) {
        if (gui->is_draw)
            turn_str = "DRAW!";
        else
            turn_str = (gui->winner == 1) ? "VICTORY! WHITE WINS!" : "VICTORY! BLACK WINS!";
    } else {
        int cur_white = (gui->game.current_player == PLAYER_WHITE);
        if (gui->mode == GUI_MODE_PVA)
            turn_str = (cur_white == gui->player_is_white) ? "Turn: PLAYER" : "Turn: AI";
        else if (gui->mode == GUI_MODE_AVA)
            turn_str = cur_white ? "Turn: AI (WHITE)" : "Turn: AI (BLACK)";
        else
            turn_str = cur_white ? "Turn: WHITE" : "Turn: BLACK";
    }

    SDL_Surface* surf = TTF_RenderUTF8_Blended(gui->font, turn_str,
                            gui->game_over ? cs : cw);
    if (surf) {
        SDL_Texture* tex = SDL_CreateTextureFromSurface(r, surf);
        SDL_Rect dst = { ox+12, panel_y+8, surf->w, surf->h };
        SDL_RenderCopy(r, tex, NULL, &dst);
        SDL_DestroyTexture(tex); SDL_FreeSurface(surf);
    }

    // Счётчик ходов без взятия (только для EvE — полезно видеть)
    if (gui->mode == GUI_MODE_AVA && !gui->game_over) {
        char no_cap[48];
        snprintf(no_cap, sizeof(no_cap), "No capture: %d/%d",
                 gui->no_capture_count, DRAW_NO_CAPTURE_LIMIT);
        SDL_Surface* s2 = TTF_RenderUTF8_Blended(gui->font_small, no_cap,
                              (SDL_Color){150,150,150,255});
        if (s2) {
            SDL_Texture* t2 = SDL_CreateTextureFromSurface(r, s2);
            SDL_Rect d2 = { ox + board_px - s2->w - 12, panel_y+10, s2->w, s2->h };
            SDL_RenderCopy(r, t2, NULL, &d2);
            SDL_DestroyTexture(t2); SDL_FreeSurface(s2);
        }
    }

    if (gui->status[0]) {
        SDL_Surface* s2 = TTF_RenderUTF8_Blended(gui->font, gui->status, cs);
        if (s2) {
            SDL_Texture* t2 = SDL_CreateTextureFromSurface(r, s2);
            SDL_Rect d2 = { ox+12, panel_y+34, s2->w, s2->h };
            SDL_RenderCopy(r, t2, NULL, &d2);
            SDL_DestroyTexture(t2); SDL_FreeSurface(s2);
        }
    }
}

static void render_game(GUI_State* gui) {
    SDL_SetRenderDrawColor(gui->renderer, 20, 20, 20, 255);
    SDL_RenderClear(gui->renderer);
    draw_board(gui);
    draw_pieces(gui);
    draw_status_panel(gui);
    SDL_RenderPresent(gui->renderer);
}

// ════════════════════════════════════════════════════════════════
//  Обработка кликов
// ════════════════════════════════════════════════════════════════

static void handle_game_click(GUI_State* gui, int mx, int my) {
    if (gui->game_over || gui->anim.phase != ANIM_NONE) return;

    int can_move = 0;
    if (gui->mode == GUI_MODE_PVP) can_move = 1;
    else if (gui->mode == GUI_MODE_PVA) {
        int cur_white = (gui->game.current_player == PLAYER_WHITE);
        can_move = (cur_white == gui->player_is_white);
    }
    if (!can_move) return;

    int row, col;
    screen_to_game(gui, mx, my, &row, &col);
    if (row < 0) return;

    // Клик на подсказку
    for (int h = 0; h < gui->hint_count; h++) {
        if (gui->hint_rows[h] == row && gui->hint_cols[h] == col) {
            Move chain[MAX_CHAIN];
            int len = get_chain(gui, gui->hint_chain_idx[h], chain);
            if (len > 0) {
                char fc[8], tc[8];
                coord_to_chess(chain[0].from_x, chain[0].from_y, fc);
                coord_to_chess(chain[len-1].to_x, chain[len-1].to_y, tc);
                snprintf(gui->status, sizeof(gui->status), "Move: %s → %s", fc, tc);
                gui->sel_row = -1; gui->sel_col = -1; gui->hint_count = 0;
                anim_start(gui, chain, len, 0);
            }
            return;
        }
    }

    // Клик на свою фигуру
    State_cell cell = gui->game.board[row][col];
    int own = 0;
    if (gui->mode == GUI_MODE_PVP) {
        own = (gui->game.current_player == PLAYER_WHITE &&
               (cell == WHITE_CH || cell == WHITE_QUEEN)) ||
              (gui->game.current_player == PLAYER_BLACK &&
               (cell == BLACK_CH || cell == BLACK_QUEEN));
    } else if (gui->mode == GUI_MODE_PVA) {
        own = gui->player_is_white
            ? (cell == WHITE_CH || cell == WHITE_QUEEN)
            : (cell == BLACK_CH || cell == BLACK_QUEEN);
    }

    if (own) {
        gui->sel_row = row; gui->sel_col = col;
        compute_hints(gui);
        snprintf(gui->status, sizeof(gui->status),
                 "Selected (%d,%d), moves: %d", row, col, gui->hint_count);
    } else {
        gui->sel_row = -1; gui->sel_col = -1;
        gui->hint_count = 0; gui->status[0] = 0;
    }
}

// ════════════════════════════════════════════════════════════════
//  Ход ИИ
// ════════════════════════════════════════════════════════════════

static void do_ai_turn(GUI_State* gui) {
    if (gui->game_over || gui->move_count == 0 || gui->anim.phase != ANIM_NONE) return;

    int ai_is_white;
    if (gui->mode == GUI_MODE_AVA)
        ai_is_white = (gui->game.current_player == PLAYER_WHITE);
    else
        ai_is_white = gui->ai_is_white;

    int idx = ai_choose_move(gui->moves, gui->move_count, &gui->game,
                             gui->difficulty, ai_is_white);
    if (idx < 0) return;

    Move chain[MAX_CHAIN];
    int len = get_chain_by_index_ai(gui->moves, gui->move_count, idx, chain);
    if (len <= 0) return;

    char fc[8], tc[8];
    coord_to_chess(chain[0].from_x, chain[0].from_y, fc);
    coord_to_chess(chain[len-1].to_x, chain[len-1].to_y, tc);
    snprintf(gui->status, sizeof(gui->status), "AI (%s): %s → %s",
             ai_is_white ? "W" : "B", fc, tc);
    log_message("AI (%s): %s → %s", ai_is_white ? "WHITE" : "BLACK", fc, tc);

    anim_start(gui, chain, len, 1);
}

static void toggle_fullscreen(GUI_State* gui) {
    gui->fullscreen = !gui->fullscreen;
    SDL_SetWindowFullscreen(gui->window,
        gui->fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

// ════════════════════════════════════════════════════════════════
//  Старт новой игры
// ════════════════════════════════════════════════════════════════

void start_new_game(GUI_State* gui, int flip_board) {
    init_game(&gui->game);
    gui->board_flipped       = flip_board;
    gui->game_over           = 0;
    gui->is_draw             = 0;
    gui->winner              = 0;
    gui->game_start_time     = SDL_GetTicks();
    gui->current_game_moves  = 0;
    gui->no_capture_count    = 0;
    gui->sel_row             = -1;
    gui->sel_col             = -1;
    gui->hint_count          = 0;
    memset(&gui->anim, 0, sizeof(gui->anim));
    gui->status[0]           = 0;

        // PvE и EvE — белые всегда ходят первыми
        gui->game.current_player = PLAYER_WHITE;


    refresh_moves(gui);
    log_message("New game: mode=%d, flip=%d", gui->mode, flip_board);
}

// ════════════════════════════════════════════════════════════════
//  Инициализация
// ════════════════════════════════════════════════════════════════

int gui_init(GUI_State* gui, int argc, char* argv[]) {
    memset(gui, 0, sizeof(*gui));
    gui->sel_row       = -1;
    gui->sel_col       = -1;
    gui->mode          = GUI_MODE_PVA;
    gui->difficulty    = DIFFICULTY_MEDIUM;
    gui->app_state     = GUI_STATE_MENU;
    gui->player_is_white = 1;
    gui->ai_is_white     = 0;
    strcpy(gui->popup_text, "Game Over");
    strcpy(gui->current_player, "Player");

    CommandLineOptions cmd;
    parse_command_line_args(argc, argv, &cmd);
    if (cmd.fullscreen) gui->fullscreen = 1;
    if (strcmp(cmd.mode,"pvp")==0)       gui->mode = GUI_MODE_PVP;
    else if (strcmp(cmd.mode,"eve")==0)  gui->mode = GUI_MODE_AVA;
    if (strcmp(cmd.difficulty,"easy")==0)      gui->difficulty = DIFFICULTY_EASY;
    else if (strcmp(cmd.difficulty,"hard")==0) gui->difficulty = DIFFICULTY_HARD;
    if (cmd.player_name[0]) strcpy(gui->current_player, cmd.player_name);

    log_info("=== GAME START ===");

    if (SDL_Init(SDL_INIT_VIDEO) != 0) { log_error("SDL_Init: %s", SDL_GetError()); return -1; }
    if (TTF_Init() != 0)               { log_error("TTF_Init: %s", TTF_GetError()); return -1; }

    int wflags = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE;
    if (gui->fullscreen) wflags |= SDL_WINDOW_FULLSCREEN_DESKTOP;

    gui->window = SDL_CreateWindow("Russian Checkers",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WINDOW_W, WINDOW_H, wflags);
    if (!gui->window) { log_error("Window: %s", SDL_GetError()); return -1; }

    gui->renderer = SDL_CreateRenderer(gui->window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!gui->renderer) { log_error("Renderer: %s", SDL_GetError()); return -1; }
    SDL_SetRenderDrawBlendMode(gui->renderer, SDL_BLENDMODE_BLEND);

    const char* fonts[] = {
        "/System/Library/Fonts/Supplemental/Arial.ttf",  
        "C:/Windows/Fonts/arial.ttf",                     
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        NULL
    };
    for (int i = 0; fonts[i]; i++) {
        gui->font = TTF_OpenFont(fonts[i], 18);
        if (gui->font) {
            gui->font_small = TTF_OpenFont(fonts[i], 13);
            gui->font_large = TTF_OpenFont(fonts[i], 28);
            break;
        }
    }
    if (!gui->font) log_warning("No font found");

    init_game(&gui->game);
    refresh_moves(gui);
    records_load(gui);
    load_game_log(gui);
    save_game_log(gui);
    log_info("GUI ready");
    return 0;
}

// ════════════════════════════════════════════════════════════════
//  Главный цикл
// ════════════════════════════════════════════════════════════════

void gui_run(GUI_State* gui) {
    int running  = 1;
    Uint32 ai_timer = 0;
    int last_y = 0, scrolling = 0;

    while (running) {
        Uint32 now = SDL_GetTicks();
        SDL_Event ev;

        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) { running = 0; break; }

            if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT) {
                switch (gui->app_state) {
                case GUI_STATE_MENU:         handle_menu_click(gui, ev.button.x, ev.button.y); break;
                case GUI_STATE_SETTINGS:     handle_settings_click(gui, ev.button.x, ev.button.y); break;
                case GUI_STATE_COLOR_SELECT: handle_color_select_click(gui, ev.button.x, ev.button.y); break;
                case GUI_STATE_BOARD_SELECT: handle_board_select_click(gui, ev.button.x, ev.button.y); break;
                case GUI_STATE_GAME:
                    if (!gui->game_over) handle_game_click(gui, ev.button.x, ev.button.y);
                    break;
                default: break;
                }
                scrolling = 1; last_y = ev.button.y;
            }
            if (ev.type == SDL_MOUSEBUTTONUP) scrolling = 0;

            if (ev.type == SDL_MOUSEMOTION && scrolling &&
                (gui->app_state == GUI_STATE_ABOUT ||
                 gui->app_state == GUI_STATE_HELP  ||
                 gui->app_state == GUI_STATE_RECORDS)) {
                gui->scroll_offset += last_y - ev.motion.y;
                if (gui->scroll_offset < 0) gui->scroll_offset = 0;
                if (gui->scroll_offset > 1000) gui->scroll_offset = 1000;
                last_y = ev.motion.y;
            }
            if (ev.type == SDL_MOUSEWHEEL &&
                (gui->app_state == GUI_STATE_ABOUT ||
                 gui->app_state == GUI_STATE_HELP  ||
                 gui->app_state == GUI_STATE_RECORDS)) {
                gui->scroll_offset -= ev.wheel.y * 20;
                if (gui->scroll_offset < 0) gui->scroll_offset = 0;
                if (gui->scroll_offset > 1000) gui->scroll_offset = 1000;
            }
            if (ev.type == SDL_MOUSEMOTION && gui->app_state == GUI_STATE_MENU) {
                gui->hover_index = -1;
                for (int i = 0; i < 6; i++) {
                    SDL_Rect* rc = &gui->menu_item_rects[i];
                    if (ev.motion.x >= rc->x && ev.motion.x <= rc->x+rc->w &&
                        ev.motion.y >= rc->y && ev.motion.y <= rc->y+rc->h) {
                        gui->hover_index = i; break;
                    }
                }
            }

            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_ESCAPE && gui->app_state != GUI_STATE_MENU)
                    gui->app_state = GUI_STATE_MENU;
                if (k == SDLK_r && (gui->app_state == GUI_STATE_GAME ||
                                    gui->app_state == GUI_STATE_POPUP)) {
                    start_new_game(gui, gui->board_flipped);
                    gui->app_state = GUI_STATE_GAME;
                    ai_timer = 0;
                }
                if (k == SDLK_F1) { gui->app_state = GUI_STATE_HELP; gui->scroll_offset = 0; }
                if (k == SDLK_F11 ||
                    (k == SDLK_RETURN && (ev.key.keysym.mod & KMOD_GUI)))
                    toggle_fullscreen(gui);
                if (gui->app_state == GUI_STATE_POPUP &&
                    (k == SDLK_RETURN || k == SDLK_SPACE))
                    gui->app_state = GUI_STATE_MENU;
            }
        }

        // Анимация
        if (gui->app_state == GUI_STATE_GAME && gui->anim.phase != ANIM_NONE) {
            if (anim_update(gui)) {
                finish_move(gui);
                ai_timer = 0;
            }
        }

        // Ход ИИ
        if (gui->app_state == GUI_STATE_GAME && !gui->game_over &&
            gui->anim.phase == ANIM_NONE && gui->move_count > 0) {
            int ai_turn = 0;
            if (gui->mode == GUI_MODE_AVA) ai_turn = 1;
            else if (gui->mode == GUI_MODE_PVA) {
                int cur_white = (gui->game.current_player == PLAYER_WHITE);
                ai_turn = (cur_white == gui->ai_is_white);
            }
            if (ai_turn) {
                if (ai_timer == 0) ai_timer = now + 400;
                else if (now >= ai_timer) { do_ai_turn(gui); ai_timer = 0; }
            }
        }

        // Попап автозакрывается только при коротком таймере
        if (gui->app_state == GUI_STATE_POPUP &&
            gui->popup_duration > 0 &&
            gui->popup_duration < 5000 &&
            now - gui->popup_start_time >= (Uint32)gui->popup_duration)
            gui->app_state = GUI_STATE_MENU;

        switch (gui->app_state) {
        case GUI_STATE_MENU:         draw_menu(gui);         break;
        case GUI_STATE_GAME:         render_game(gui);       break;
        case GUI_STATE_SETTINGS:     draw_settings(gui);     break;
        case GUI_STATE_COLOR_SELECT: draw_color_select(gui); break;
        case GUI_STATE_BOARD_SELECT: draw_board_select(gui); break;
        case GUI_STATE_ABOUT:        draw_about(gui);        break;
        case GUI_STATE_HELP:         draw_help(gui);         break;
        case GUI_STATE_RECORDS:      draw_records(gui);      break;
        case GUI_STATE_POPUP:
            render_game(gui);
            draw_popup(gui);
            break;
        }
        SDL_Delay(16);
    }
}

void gui_destroy(GUI_State* gui) {
    records_save(gui);
    save_game_log(gui);
    if (gui->font)       TTF_CloseFont(gui->font);
    if (gui->font_small) TTF_CloseFont(gui->font_small);
    if (gui->font_large) TTF_CloseFont(gui->font_large);
    if (gui->renderer)   SDL_DestroyRenderer(gui->renderer);
    if (gui->window)     SDL_DestroyWindow(gui->window);
    TTF_Quit();
    SDL_Quit();
    log_message("Cleanup complete");
}