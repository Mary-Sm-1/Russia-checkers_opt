#define _CRT_SECURE_NO_WARNINGS
#include "gui_menu.h"
#include "gui.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// Получить реальный размер окна SDL (работает и в полноэкран)
static void win_size(GUI_State* gui, int* w, int* h) {
    SDL_GetWindowSize(gui->window, w, h);
}

// Вспомогательная функция: нарисовать текст в точке (x, y)
static void draw_text(SDL_Renderer* r, TTF_Font* font,
                      const char* text, SDL_Color color, int x, int y) {
    if (!font || !text || text[0] == '\0') return;
    SDL_Surface* s = TTF_RenderUTF8_Blended(font, text, color); // рендерит текст в поверхность
    if (!s) return;
    SDL_Texture* t = SDL_CreateTextureFromSurface(r, s); // загрузка в видеопамять для отрисовки изображение(текстура)
    if (t) {
        SDL_Rect d = { x, y, s->w, s->h }; // прямоугольник для позиционирования
        SDL_RenderCopy(r, t, NULL, &d); // Копирование текстуры в рендер
        SDL_DestroyTexture(t); // Уничтожение текстуры(освобождение видеопамяти)
    }
    SDL_FreeSurface(s);
}

// Нарисовать текст по центру горизонтали в точке y
static void draw_text_center(SDL_Renderer* r, TTF_Font* font,
                              const char* text, SDL_Color color, int cx, int y) { // вместо x центр cx
    if (!font || !text || text[0] == '\0') return;
    SDL_Surface* s = TTF_RenderUTF8_Blended(font, text, color);
    if (!s) return;
    SDL_Texture* t = SDL_CreateTextureFromSurface(r, s);
    if (t) {
        SDL_Rect d = { cx - s->w / 2, y, s->w, s->h }; // центр минус половина ширины
        SDL_RenderCopy(r, t, NULL, &d);
        SDL_DestroyTexture(t);
    }
    SDL_FreeSurface(s);
}

// ════════════════════════════════════════════════════════════════
//  ГЛАВНОЕ МЕНЮ
// ════════════════════════════════════════════════════════════════

void draw_menu(GUI_State* gui) {
    SDL_Renderer* r = gui->renderer;
    int W, H;
    win_size(gui, &W, &H);

    SDL_SetRenderDrawColor(r, COLOR_MENU_BG);
    SDL_RenderClear(r);

    SDL_Color title_c = { COLOR_TITLE };
    TTF_Font* fnt = gui->font_large ? gui->font_large : gui->font;
    draw_text_center(r, fnt, "RUSSIAN CHECKERS", title_c, W / 2, H / 6);

    const char* items[] = { "START GAME", "SETTINGS", "RECORDS", "HELP", "ABOUT", "EXIT" };
    // высота каждого пункта и всех, координата первого
    int item_h   = 55;
    int total_h  = 6 * item_h;
    int start_y  = H / 2 - total_h / 2;

    for (int i = 0; i < 6; i++) {
        // если индекс пункта под мышкой равен текущему i - подсветка
        SDL_Color color = (gui->hover_index == i) 
            ? (SDL_Color){ 255, 255, 100, 255 }
            : (SDL_Color){ 200, 200, 200, 255 };
        int iy = start_y + i * item_h;

        SDL_Surface* s = TTF_RenderUTF8_Blended(fnt, items[i], color);
        if (s) {
            SDL_Texture* t = SDL_CreateTextureFromSurface(r, s);
            int ix = W / 2 - s->w / 2;
            gui->menu_item_rects[i] = (SDL_Rect){ ix, iy, s->w, s->h };
            SDL_RenderCopy(r, t, NULL, &gui->menu_item_rects[i]);
            SDL_DestroyTexture(t);
            SDL_FreeSurface(s);
        }
    }
    
    SDL_Color gray = { 150, 150, 150, 255 };
    if (gui->font_small) {
        const char* mt = "Current: PvP";
        if (gui->mode == GUI_MODE_PVA) mt = "Current: PvE";
        if (gui->mode == GUI_MODE_AVA) mt = "Current: EvE";
        draw_text_center(r, gui->font_small, mt, gray, W / 2, H - 50);
        draw_text_center(r, gui->font_small,
            "Run with --help for command line info", gray, W / 2, H - 26);
    }

    SDL_RenderPresent(r); // Показ всего нарисованного
}

void handle_menu_click(GUI_State* gui, int mx, int my) { // mx, my - координаты клика мыши
    for (int i = 0; i < 6; i++) {
        SDL_Rect* rc = &gui->menu_item_rects[i]; // берем прямоугольник пункта
        if (mx >= rc->x && mx <= rc->x + rc->w &&
            my >= rc->y && my <= rc->y + rc->h) {
            switch (i) {
            case 0:
                if (gui->mode == GUI_MODE_PVP)
                    gui->app_state = GUI_STATE_BOARD_SELECT;
                else if (gui->mode == GUI_MODE_PVA)
                    gui->app_state = GUI_STATE_COLOR_SELECT;
                else {
                    start_new_game(gui, 0);
                    gui->app_state = GUI_STATE_GAME;
                }
                break;
            case 1: gui->app_state = GUI_STATE_SETTINGS; gui->scroll_offset = 0; break;
            case 2: records_load(gui); gui->app_state = GUI_STATE_RECORDS; gui->scroll_offset = 0; break;
            case 3: gui->app_state = GUI_STATE_HELP;    gui->scroll_offset = 0; break;
            case 4: gui->app_state = GUI_STATE_ABOUT;   gui->scroll_offset = 0; break;
            case 5: log_message("Exit by user"); exit(0); break;
            }
            return;
        }
    }
}

// ════════════════════════════════════════════════════════════════
//  НАСТРОЙКИ
// ════════════════════════════════════════════════════════════════

void draw_settings(GUI_State* gui) {
    SDL_Renderer* r = gui->renderer;
    int W, H;
    win_size(gui, &W, &H);

    SDL_SetRenderDrawColor(r, COLOR_MENU_BG);
    SDL_RenderClear(r);

    SDL_Color title_c = { COLOR_TITLE };
    SDL_Color white   = { 255, 255, 255, 255 };
    SDL_Color green   = { 100, 200, 100, 255 };

    draw_text_center(r, gui->font_large ? gui->font_large : gui->font,
                     "SETTINGS", title_c, W / 2, 30);

    int lx = W / 4;
    int y  = 110;
    int ih = 42;

    draw_text(r, gui->font, "GAME MODE:", title_c, lx, y);
    y += ih;

    gui->menu_item_rects[0] = (SDL_Rect){ lx + 20, y, 400, ih };
    draw_text(r, gui->font, "  > PvP - Player vs Player",
              gui->mode == GUI_MODE_PVP ? green : white, lx + 20, y);
    y += ih;

    gui->menu_item_rects[1] = (SDL_Rect){ lx + 20, y, 400, ih };
    draw_text(r, gui->font, "  > PvE - Player vs AI",
              gui->mode == GUI_MODE_PVA ? green : white, lx + 20, y);
    y += ih;

    gui->menu_item_rects[2] = (SDL_Rect){ lx + 20, y, 400, ih };
    draw_text(r, gui->font, "  > EvE - AI vs AI",
              gui->mode == GUI_MODE_AVA ? green : white, lx + 20, y);
    y += ih * 2;

    if (gui->mode != GUI_MODE_PVP) {
        draw_text(r, gui->font, "DIFFICULTY:", title_c, lx, y);
        y += ih;

        gui->menu_item_rects[3] = (SDL_Rect){ lx + 20, y, 400, ih };
        draw_text(r, gui->font, "  > Easy",
                  gui->difficulty == DIFFICULTY_EASY ? green : white, lx + 20, y);
        y += ih;

        gui->menu_item_rects[4] = (SDL_Rect){ lx + 20, y, 400, ih };
        draw_text(r, gui->font, "  > Medium",
                  gui->difficulty == DIFFICULTY_MEDIUM ? green : white, lx + 20, y);
        y += ih;

        gui->menu_item_rects[5] = (SDL_Rect){ lx + 20, y, 400, ih };
        draw_text(r, gui->font, "  > Hard",
                  gui->difficulty == DIFFICULTY_HARD ? green : white, lx + 20, y);
    } else { //для PvP нет сложности
        gui->menu_item_rects[3] = (SDL_Rect){ 0, 0, 0, 0 };
        gui->menu_item_rects[4] = (SDL_Rect){ 0, 0, 0, 0 };
        gui->menu_item_rects[5] = (SDL_Rect){ 0, 0, 0, 0 };
    }

    // Кнопка назад
    gui->menu_item_rects[6] = (SDL_Rect){ W / 2 - 100, H - 60, 200, 40 };
    SDL_SetRenderDrawColor(r, 60, 80, 60, 255);
    SDL_RenderFillRect(r, &gui->menu_item_rects[6]);
    draw_text_center(r, gui->font, "BACK TO MENU", green, W / 2, H - 52);

    SDL_RenderPresent(r);
}

void handle_settings_click(GUI_State* gui, int mx, int my) {
    for (int i = 0; i <= 6; i++) {
        SDL_Rect* rc = &gui->menu_item_rects[i];
        if (rc->w == 0) continue;
        if (mx >= rc->x && mx <= rc->x + rc->w &&
            my >= rc->y && my <= rc->y + rc->h) {
            switch (i) {
            case 0: gui->mode = GUI_MODE_PVP; break;
            case 1: gui->mode = GUI_MODE_PVA; break;
            case 2: gui->mode = GUI_MODE_AVA; break;
            case 3: if (gui->mode != GUI_MODE_PVP) gui->difficulty = DIFFICULTY_EASY;   break;
            case 4: if (gui->mode != GUI_MODE_PVP) gui->difficulty = DIFFICULTY_MEDIUM; break;
            case 5: if (gui->mode != GUI_MODE_PVP) gui->difficulty = DIFFICULTY_HARD;   break;
            case 6: gui->app_state = GUI_STATE_MENU; break;
            }
            log_message("Settings: mode=%d diff=%d", gui->mode, gui->difficulty);
            return;
        }
    }
}

// ════════════════════════════════════════════════════════════════
//  ВЫБОР ПОЛОЖЕНИЯ ДОСКИ (PvP)
// ════════════════════════════════════════════════════════════════

void draw_board_select(GUI_State* gui) {
    SDL_Renderer* r = gui->renderer;
    int W, H;
    win_size(gui, &W, &H);
    // очистка экрана
    SDL_SetRenderDrawColor(r, COLOR_MENU_BG); 
    SDL_RenderClear(r);

    SDL_Color title_c = { COLOR_TITLE };
    draw_text_center(r, gui->font_large ? gui->font_large : gui->font,
                     "CHOOSE BOARD POSITION", title_c, W / 2, H / 5);

    int bw = 200, bh = 80, gap = 30; // размеры кнопок
    int by = H / 2 - bh / 2;

    // Белые снизу
    gui->menu_item_rects[0] = (SDL_Rect){ W/2 - bw - bw/2 - gap, by, bw, bh };
    SDL_SetRenderDrawColor(r, 220, 220, 220, 255);
    SDL_RenderFillRect(r, &gui->menu_item_rects[0]);
    draw_text_center(r, gui->font, "WHITE AT BOTTOM",
                     (SDL_Color){ 0, 0, 0, 255 },
                     gui->menu_item_rects[0].x + bw / 2,
                     gui->menu_item_rects[0].y + bh / 2 - 10);

    // Чёрные снизу
    gui->menu_item_rects[1] = (SDL_Rect){ W/2 - bw/2, by, bw, bh };
    SDL_SetRenderDrawColor(r, 40, 40, 40, 255);
    SDL_RenderFillRect(r, &gui->menu_item_rects[1]);
    draw_text_center(r, gui->font, "BLACK AT BOTTOM",
                     (SDL_Color){ 255, 255, 255, 255 },
                     gui->menu_item_rects[1].x + bw / 2,
                     gui->menu_item_rects[1].y + bh / 2 - 10);

    // Случайный
    gui->menu_item_rects[2] = (SDL_Rect){ W/2 + bw/2 + gap, by, bw, bh };
    SDL_SetRenderDrawColor(r, 80, 80, 120, 255);
    SDL_RenderFillRect(r, &gui->menu_item_rects[2]);
    draw_text_center(r, gui->font, "RANDOM",
                     (SDL_Color){ 255, 255, 200, 255 },
                     gui->menu_item_rects[2].x + bw / 2,
                     gui->menu_item_rects[2].y + bh / 2 - 10);

    // Назад
    gui->menu_item_rects[3] = (SDL_Rect){ W/2 - 80, by + bh + 40, 160, 38 };
    SDL_SetRenderDrawColor(r, 60, 60, 90, 255);
    SDL_RenderFillRect(r, &gui->menu_item_rects[3]);
    draw_text_center(r, gui->font, "BACK",
                     (SDL_Color){ 255, 255, 255, 255 },
                     W / 2, by + bh + 40 + 10);

    SDL_RenderPresent(r);
}

void handle_board_select_click(GUI_State* gui, int mx, int my) {
    for (int i = 0; i < 4; i++) {
        SDL_Rect* rc = &gui->menu_item_rects[i];
        if (mx >= rc->x && mx <= rc->x + rc->w &&
            my >= rc->y && my <= rc->y + rc->h) {
            if (i == 0) { start_new_game(gui, 0); gui->app_state = GUI_STATE_GAME; }
            if (i == 1) { start_new_game(gui, 1); gui->app_state = GUI_STATE_GAME; }
            if (i == 2) {
                int flip = rand() % 2;
                start_new_game(gui, flip);
                gui->app_state = GUI_STATE_GAME;
            }
            if (i == 3) { gui->app_state = GUI_STATE_MENU; }
            return;
            }
    }
}

// ════════════════════════════════════════════════════════════════
//  ВЫБОР ЦВЕТА (PvE)
// ════════════════════════════════════════════════════════════════

void draw_color_select(GUI_State* gui) {
    SDL_Renderer* r = gui->renderer;
    int W, H;
    win_size(gui, &W, &H);

    SDL_SetRenderDrawColor(r, COLOR_MENU_BG);
    SDL_RenderClear(r);

    SDL_Color title_c = { COLOR_TITLE };
    draw_text_center(r, gui->font_large ? gui->font_large : gui->font,
                     "CHOOSE YOUR COLOR", title_c, W / 2, H / 5);

    int bw = 220, bh = 90, gap = 40;
    int by = H / 2 - bh / 2;

    // Играть за белых
    gui->menu_item_rects[0] = (SDL_Rect){ W / 2 - bw - gap / 2, by, bw, bh };
    SDL_SetRenderDrawColor(r, 220, 220, 220, 255);
    SDL_RenderFillRect(r, &gui->menu_item_rects[0]);
    draw_text_center(r, gui->font, "PLAY AS WHITE",
                     (SDL_Color){ 0, 0, 0, 255 },
                     gui->menu_item_rects[0].x + bw / 2,
                     gui->menu_item_rects[0].y + bh / 2 - 10);

    // Играть за чёрных
    gui->menu_item_rects[1] = (SDL_Rect){ W / 2 + gap / 2, by, bw, bh };
    SDL_SetRenderDrawColor(r, 40, 40, 40, 255);
    SDL_RenderFillRect(r, &gui->menu_item_rects[1]);
    draw_text_center(r, gui->font, "PLAY AS BLACK",
                     (SDL_Color){ 255, 255, 255, 255 },
                     gui->menu_item_rects[1].x + bw / 2,
                     gui->menu_item_rects[1].y + bh / 2 - 10);

    // Назад
    gui->menu_item_rects[2] = (SDL_Rect){ W / 2 - 80, by + bh + 40, 160, 38 };
    SDL_SetRenderDrawColor(r, 80, 80, 120, 255);
    SDL_RenderFillRect(r, &gui->menu_item_rects[2]);
    draw_text_center(r, gui->font, "BACK",
                     (SDL_Color){ 255, 255, 255, 255 },
                     W / 2, by + bh + 40 + 10);

    SDL_RenderPresent(r);
}

void handle_color_select_click(GUI_State* gui, int mx, int my) {
    for (int i = 0; i < 3; i++) {
        SDL_Rect* rc = &gui->menu_item_rects[i];
        if (mx >= rc->x && mx <= rc->x + rc->w &&
            my >= rc->y && my <= rc->y + rc->h) {
            if (i == 0) {
                gui->player_is_white = 1;
                gui->ai_is_white     = 0;
                start_new_game(gui, 0);
                gui->app_state = GUI_STATE_GAME;
            }
            if (i == 1) {
                gui->player_is_white = 0;
                gui->ai_is_white     = 1;
                start_new_game(gui, 1);
                gui->app_state = GUI_STATE_GAME;
            }
            if (i == 2) {
                gui->app_state = GUI_STATE_MENU;
            }
            return;
        }
    }
}

// ════════════════════════════════════════════════════════════════
//  ВСПЛЫВАЮЩЕЕ ОКНО
// ════════════════════════════════════════════════════════════════

void draw_popup(GUI_State* gui) {
    SDL_Renderer* r = gui->renderer;
    int W, H;
    win_size(gui, &W, &H);

    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 200);
    SDL_Rect full = { 0, 0, W, H };
    SDL_RenderFillRect(r, &full);

    int pw = 460, ph = 170;
    SDL_Rect pr = { W / 2 - pw / 2, H / 2 - ph / 2, pw, ph };
    SDL_SetRenderDrawColor(r, 50, 50, 80, 255);
    SDL_RenderFillRect(r, &pr);
    SDL_SetRenderDrawColor(r, COLOR_TITLE);
    SDL_RenderDrawRect(r, &pr);

    SDL_Color title_c = { COLOR_TITLE };
    SDL_Color gray    = { 180, 180, 180, 255 };

    draw_text_center(r, gui->font_large ? gui->font_large : gui->font,
                     gui->popup_text, title_c, W / 2, H / 2 - 24);
    draw_text_center(r, gui->font,
                     "Press R for new game | ESC for menu",
                     gray, W / 2, H / 2 + 44);


}

// ════════════════════════════════════════════════════════════════
//  О ПРОГРАММЕ
// ════════════════════════════════════════════════════════════════

void draw_about(GUI_State* gui) {
    SDL_Renderer* r = gui->renderer;
    int W, H;
    win_size(gui, &W, &H);
    (void)H;

    SDL_SetRenderDrawColor(r, COLOR_MENU_BG);
    SDL_RenderClear(r);

    int y = 60 - gui->scroll_offset;
    SDL_Color title_c = { COLOR_TITLE };
    SDL_Color gray    = { 180, 180, 180, 255 };

    const char* lines[] = {
        "ABOUT",
        "Russian Checkers v2.0",
        "Saint Petersburg Polytechnic University",
        "Institute of Computer Science and Cybersecurity",
        "",
        "Course Project: Russian Checkers",
        "",
        "Developed by:",
        "Anichkina Natalya Ilinichna",
        "Smirnova Mariya Andreevna",
        "",
        "Group: 5131001/50601",
        "Saint Petersburg, 2026",
        "",
        "Features:",
        "- 3 AI difficulty levels (Minimax algorithm)",
        "- Fullscreen mode (Cmd+Enter / F11)",
        "- Game history & player records",
        "- PvP, PvE, EvE game modes",
        "- Draw detection (30 moves without capture)",
        "- Board labels (a-h, 1-8)",
        "- Capture animation",
        "- Side selection for PvP and PvE",
        "",
        "Press ESC to return"
    };
    int n = (int)(sizeof(lines) / sizeof(lines[0]));

    for (int i = 0; i < n; i++) {
        SDL_Color c = (i == 0) ? title_c : gray;
        if (lines[i][0] != '\0')
            draw_text_center(r, gui->font, lines[i], c, W / 2, y);
        y += 30;
    }
    SDL_RenderPresent(r);
}

// ════════════════════════════════════════════════════════════════
//  СПРАВКА
// ════════════════════════════════════════════════════════════════

void draw_help(GUI_State* gui) {
    SDL_Renderer* r = gui->renderer;
    int W, H;
    win_size(gui, &W, &H);
    (void)H;

    SDL_SetRenderDrawColor(r, COLOR_MENU_BG);
    SDL_RenderClear(r);

    int y   = 60 - gui->scroll_offset;
    int lx  = W / 5;
    SDL_Color title_c = { COLOR_TITLE };
    SDL_Color gray    = { 180, 180, 180, 255 };

    const char* lines[] = {
        "HELP - HOW TO PLAY",
        "",
        "COMMAND LINE:",
        "  --help, -h           Show help",
        "  --fullscreen, -f     Start fullscreen",
        "  --mode [pvp|pve|eve]",
        "  --difficulty [easy|medium|hard]",
        "  --player NAME        Set player name",
        "",
        "CONTROLS:",
        "  Mouse click          Select piece / move",
        "  R                    Restart game",
        "  ESC                  Back to menu",
        "  F1                   Open help",
        "  F11 / Cmd+Enter      Toggle fullscreen",
        "",
        "GAME RULES:",
        "  White moves first (bottom of board)",
        "  Capturing is mandatory",
        "  King moves any distance diagonally",
        "  Win by capturing all opponent pieces",
        "  DRAW: 30 moves without any capture",
        "",
        "BOARD NOTATION:",
        "  Columns: a (left) to h (right)",
        "  Rows: 1 (bottom) to 8 (top)",
        "",
        "SCORING:",
        "  PvP win: +5 pts",
        "  PvE win: +10 pts",
        "",
        "Press ESC to return"
    };
    int n = (int)(sizeof(lines) / sizeof(lines[0]));

    for (int i = 0; i < n; i++) {
        SDL_Color c = (i == 0) ? title_c : gray;
        draw_text(r, gui->font, lines[i], c, lx, y);
        y += 27;
    }
    SDL_RenderPresent(r);
}

// ════════════════════════════════════════════════════════════════
//  РЕКОРДЫ
// ════════════════════════════════════════════════════════════════

void draw_records(GUI_State* gui) {
    SDL_Renderer* r = gui->renderer;
    int W, H;
    win_size(gui, &W, &H);

    SDL_SetRenderDrawColor(r, COLOR_MENU_BG);
    SDL_RenderClear(r);

    SDL_Color title_c = { COLOR_TITLE };
    SDL_Color white   = { 200, 200, 200, 255 };
    SDL_Color gray    = { 120, 120, 120, 255 };

    TTF_Font* fnt = gui->font_large ? gui->font_large : gui->font;
    draw_text_center(r, fnt, "PLAYER RECORDS", title_c, W / 2, 20);

    int y   = 90 - gui->scroll_offset;
    int x0  = W / 8;
    int cols[5] = { x0, x0 + 220, x0 + 320, x0 + 420, x0 + 520 };
    const char* hdrs[] = { "Player", "Score", "Wins", "Losses", "Last Game" };
    TTF_Font* sf = gui->font_small ? gui->font_small : gui->font;

    for (int i = 0; i < 5; i++)
        draw_text(r, sf, hdrs[i], title_c, cols[i], y);
    y += 28;

    SDL_SetRenderDrawColor(r, COLOR_TITLE);
    SDL_RenderDrawLine(r, x0 - 10, y - 2, W - x0 / 2, y - 2);

    if (gui->record_count == 0) {
        draw_text_center(r, gui->font, "No records yet. Play a game!",
                         (SDL_Color){ 150, 150, 150, 255 }, W / 2, y + 40);
    } else {
        for (int i = 0; i < gui->record_count && i < 15; i++) {
            char sc[16], wi[16], lo[16];
            sprintf(sc, "%d", gui->records[i].score);
            sprintf(wi, "%d", gui->records[i].wins);
            sprintf(lo, "%d", gui->records[i].losses);
            const char* data[5] = {
                gui->records[i].player_name, sc, wi, lo, gui->records[i].date
            };
            SDL_Color tc = (i == 0 && gui->records[i].score > 0)
                ? (SDL_Color){ 255, 215, 0, 255 } : white;
            for (int j = 0; j < 5; j++)
                draw_text(r, sf, data[j], tc, cols[j], y);
            y += 28;
            if (y > H - 60) break;
        }
    }

    draw_text_center(r, gui->font_small ? gui->font_small : gui->font,
                     "Press ESC to return | Scroll with mouse",
                     gray, W / 2, H - 24);

    SDL_RenderPresent(r);
}