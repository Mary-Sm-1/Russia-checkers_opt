#ifndef COURSE_PROJECT_GUI_MENU_H
#define COURSE_PROJECT_GUI_MENU_H

#include "gui.h"

void draw_menu(GUI_State* gui);
void handle_menu_click(GUI_State* gui, int mx, int my);

void draw_settings(GUI_State* gui);
void handle_settings_click(GUI_State* gui, int mx, int my);

void draw_board_select(GUI_State* gui);
void handle_board_select_click(GUI_State* gui, int mx, int my);

void draw_color_select(GUI_State* gui);
void handle_color_select_click(GUI_State* gui, int mx, int my);

void draw_about(GUI_State* gui);
void draw_help(GUI_State* gui);
void draw_records(GUI_State* gui);
void draw_popup(GUI_State* gui);

#endif // COURSE_PROJECT_GUI_MENU_H