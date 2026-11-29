#ifndef COURSE_PROJECT_GUI_H
#define COURSE_PROJECT_GUI_H

#include "engine.h"
#include "ai.h"
#include "utils.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

// ─── Размеры окна ───────────────────────────────────────────────
#define WINDOW_W   1280
#define WINDOW_H    800
#define CELL_SIZE    80

// BOARD_OFFSET_X/Y вычисляются динамически через get_board_origin()
// Оставляем как заглушки — НЕ используются для доски
#define BOARD_OFFSET_X  0
#define BOARD_OFFSET_Y  0

// ─── Правило ничьей ─────────────────────────────────────────────
// Ничья если 30 ходов без взятия (как в шашечных правилах)
#define DRAW_NO_CAPTURE_LIMIT  30

// ─── Цвета ──────────────────────────────────────────────────────
#define COLOR_LIGHT_CELL   235, 209, 166, 255
#define COLOR_DARK_CELL     77,  53,  27, 255
#define COLOR_SELECTED      80, 200,  80, 200
#define COLOR_HINT         200, 230,  80, 180
#define COLOR_WHITE_PIECE  240, 240, 240, 255
#define COLOR_BLACK_PIECE   30,  30,  30, 255
#define COLOR_QUEEN_RING   255, 200,   0, 255
#define COLOR_PANEL_BG      30,  30,  40, 255
#define COLOR_TEXT_WHITE   255, 255, 255, 255
#define COLOR_TEXT_STATUS  200, 200, 100, 255
#define COLOR_MENU_BG       20,  20,  40, 255
#define COLOR_MENU_HOVER   100, 100, 150, 255
#define COLOR_POPUP_BG       0,   0,   0, 220
#define COLOR_SCROLLBAR    100, 100, 120, 200
#define COLOR_TITLE        255,  80,  80, 255
#define COLOR_LABEL         180, 180, 180, 255

// ─── Анимация ───────────────────────────────────────────────────
#define ANIM_STEP_MS   200
#define ANIM_FADE_MS   150

typedef enum { ANIM_NONE, ANIM_MOVING, ANIM_FADING } AnimPhase;

typedef struct {
    int row, col;
    State_cell type;
    float alpha;
} CapturedPiece;

typedef struct {
    AnimPhase  phase;
    Move       chain[MAX_CHAIN];
    int        chain_len;
    int        step;
    State_cell piece_type;
    float      from_px, from_py;
    float      to_px,   to_py;
    float      cur_px,  cur_py;
    CapturedPiece captured[MAX_CHAIN];
    int           captured_count;
    Uint32     phase_start;
    int        is_ai;
} Anim;

// ─── Состояния приложения ───────────────────────────────────────
typedef enum {
    GUI_STATE_MENU,
    GUI_STATE_GAME,
    GUI_STATE_ABOUT,
    GUI_STATE_HELP,
    GUI_STATE_RECORDS,
    GUI_STATE_SETTINGS,
    GUI_STATE_POPUP,
    GUI_STATE_COLOR_SELECT,
    GUI_STATE_BOARD_SELECT
} GUI_AppState;

typedef enum {
    GUI_MODE_PVP,
    GUI_MODE_PVA,
    GUI_MODE_AVA
} GUI_Mode;
// Структура для записи игры
typedef struct {
    char date[20];
    char time[10];
    char mode[20];
    char winner[20];
    int  moves_count;
    int  game_duration_sec;
} GameRecord;

typedef struct {
    char player_name[32];
    int  score;
    int  wins;
    int  losses;
    char date[20];
} Record;

typedef struct {
    SDL_Window*   window;
    SDL_Renderer* renderer;
    TTF_Font*     font;
    TTF_Font*     font_small;
    TTF_Font*     font_large;

    Game_state    game; // состояние доски и текущий игрок
    GUI_Mode      mode;
    Difficulty    difficulty;
    GUI_AppState  app_state; // текущий экран

    Move          moves[MAX_MOVES]; // массив перемешений
    int           move_count;

    int           sel_row;
    int           sel_col;
    // подсказка хода
    int           hint_rows[MAX_MOVES];
    int           hint_cols[MAX_MOVES];
    int           hint_chain_idx[MAX_MOVES];
    int           hint_count;

    int           game_over;
    int           winner;       // 1=белые, -1=чёрные, 0=ничья
    int           is_draw;      // 1 если игра завершилась ничьёй
    char          status[128];
    // Меню и UI 
    int           menu_selected;  // Выбранный пункт меню
    int           hover_index; // На какой пункт наведена мышь
    int           fullscreen;
    SDL_Rect      menu_item_rects[10]; //прямоугольники пунктов

    int           scroll_offset;
    int           scroll_max;

    Record        records[100];
    int           record_count;
    char          current_player[32];

    GameRecord    game_log[1000];
    int           game_log_count;

    Uint32        game_start_time;
    int           current_game_moves;

    char          popup_text[256];
    Uint32        popup_start_time;
    int           popup_duration;

    int           back_request;

    // Переворот доски и выбор стороны
    int           board_flipped;
    int           player_is_white;
    int           ai_is_white;

    // Ничья: счётчик ходов без взятия
    int           no_capture_count;

    Move          last_white_move;
    Move          last_black_move;

    Anim          anim;
} GUI_State;


int  gui_init(GUI_State* gui, int argc, char* argv[]);
void gui_run(GUI_State* gui);
void gui_destroy(GUI_State* gui);

void records_load(GUI_State* gui);
void records_save(GUI_State* gui);
void record_add(GUI_State* gui, const char* name, int score, int wins, int losses);
void save_game_log(GUI_State* gui);
void load_game_log(GUI_State* gui);
void log_game_result(GUI_State* gui, const char* winner_name);
void coord_to_chess(int row, int col, char* out);
void refresh_moves(GUI_State* gui);
void start_new_game(GUI_State* gui, int flip_board);

void print_command_line_help(void);

#endif 