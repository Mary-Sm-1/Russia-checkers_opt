#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <time.h>
#include <stdarg.h>

// ─── Логирование ─────────────────────────────────────────────────
void log_message(const char* format, ...);
void log_error(const char* format, ...);
void log_info(const char* format, ...);
void log_warning(const char* format, ...);

// ─── Время и дата ───────────────────────────────────────────────
void get_current_date(char* buffer, int size);
void get_current_time(char* buffer, int size);
void get_current_datetime(char* buffer, int size);

// ─── Работа с файлами ───────────────────────────────────────────
int file_exists(const char* filename);
void ensure_directory(const char* path);

// ─── Строковые утилиты ──────────────────────────────────────────
void trim(char* str);
void to_upper(char* str);
void to_lower(char* str);

// ─── Параметры командной строки ─────────────────────────────────
typedef struct {
    int fullscreen;
    char mode[16];
    char difficulty[16];
    char player_name[32];
    int show_help;
} CommandLineOptions;

void parse_command_line_args(int argc, char* argv[], CommandLineOptions* options);
void print_command_line_help();
void apply_command_line_options(void* gui, CommandLineOptions* options);

#endif