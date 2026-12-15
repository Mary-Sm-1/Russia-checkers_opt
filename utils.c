#define _CRT_SECURE_NO_WARNINGS
#include "utils.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#ifdef _WIN32
//#include <windows.h>
#include <direct.h>
#define mkdir _mkdir
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

// ════════════════════════════════════════════════════════════════
//  Логирование
// ════════════════════════════════════════════════════════════════

void log_message(const char* format, ...) {
    FILE* log = fopen("debug.log", "a");
    if (!log) return;

    char time_buf[26];
    get_current_datetime(time_buf, sizeof(time_buf));
    fprintf(log, "[%s] ", time_buf);

    va_list args;
    va_start(args, format);
    vfprintf(log, format, args);
    va_end(args);
    fprintf(log, "\n");
    fflush(log);
    fclose(log);
}

void log_error(const char* format, ...) {
    FILE* log = fopen("debug.log", "a");
    if (!log) return;

    char time_buf[26];
    get_current_datetime(time_buf, sizeof(time_buf));
    fprintf(log, "[%s] [ERROR] ", time_buf);

    va_list args;
    va_start(args, format);
    vfprintf(log, format, args);
    va_end(args);
    fprintf(log, "\n");
    fflush(log);
    fclose(log);

    printf("[ERROR] ");
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
}

void log_info(const char* format, ...) {
    FILE* log = fopen("debug.log", "a");
    if (!log) return;

    char time_buf[26];
    get_current_datetime(time_buf, sizeof(time_buf));
    fprintf(log, "[%s] [INFO] ", time_buf);

    va_list args;
    va_start(args, format);
    vfprintf(log, format, args);
    va_end(args);
    fprintf(log, "\n");
    fflush(log);
    fclose(log);
}

void log_warning(const char* format, ...) {
    FILE* log = fopen("debug.log", "a");
    if (!log) return;

    char time_buf[26];
    get_current_datetime(time_buf, sizeof(time_buf));
    fprintf(log, "[%s] [WARNING] ", time_buf);

    va_list args;
    va_start(args, format);
    vfprintf(log, format, args);
    va_end(args);
    fprintf(log, "\n");
    fflush(log);
    fclose(log);
}

// ════════════════════════════════════════════════════════════════
//  Время и дата
// ════════════════════════════════════════════════════════════════

void get_current_date(char* buffer, int size) {
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    strftime(buffer, size, "%Y-%m-%d", tm_info);
}

void get_current_time(char* buffer, int size) {
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    strftime(buffer, size, "%H:%M:%S", tm_info);
}

void get_current_datetime(char* buffer, int size) {
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", tm_info);
}

// ════════════════════════════════════════════════════════════════
//  Работа с файлами
// ════════════════════════════════════════════════════════════════

int file_exists(const char* filename) {
    FILE* f = fopen(filename, "r");
    if (f) {
        fclose(f);
        return 1;
    }
    return 0;
}

void ensure_directory(const char* path) {
#ifdef _WIN32
    mkdir(path);
#else
    mkdir(path, 0755);
#endif
}

// ════════════════════════════════════════════════════════════════
//  Строковые утилиты
// ════════════════════════════════════════════════════════════════

void trim(char* str) {
    int i;
    int len = strlen(str);

    // Удаляем пробелы в начале
    for (i = 0; i < len && (str[i] == ' ' || str[i] == '\t' || str[i] == '\n'); i++);
    if (i > 0) {
        memmove(str, str + i, len - i + 1);
        len -= i;
    }

    // Удаляем пробелы в конце
    for (i = len - 1; i >= 0 && (str[i] == ' ' || str[i] == '\t' || str[i] == '\n'); i--);
    str[i + 1] = '\0';
}

void to_upper(char* str) {
    for (int i = 0; str[i]; i++) {
        str[i] = toupper((unsigned char)str[i]);
    }
}

void to_lower(char* str) {
    for (int i = 0; str[i]; i++) {
        str[i] = tolower((unsigned char)str[i]);
    }
}

// ════════════════════════════════════════════════════════════════
//  Параметры командной строки
// ════════════════════════════════════════════════════════════════

void parse_command_line_args(int argc, char* argv[], CommandLineOptions* options) {
    // Инициализация значений по умолчанию
    memset(options, 0, sizeof(*options));
    options->fullscreen = 0;
    strcpy(options->mode, "pve");
    strcpy(options->difficulty, "medium");
    strcpy(options->player_name, "Player");
    options->show_help = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "/?") == 0) {
            options->show_help = 1;
        }
        else if (strcmp(argv[i], "--fullscreen") == 0 || strcmp(argv[i], "-f") == 0) {
            options->fullscreen = 1;
            log_info("Fullscreen mode enabled via command line");
        }
        else if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc) {
            i++;
            strncpy(options->mode, argv[i], 15);
            options->mode[15] = '\0';
            to_lower(options->mode);
            log_info("Mode set via command line: %s", options->mode);
        }
        else if (strcmp(argv[i], "--difficulty") == 0 && i + 1 < argc) {
            i++;
            strncpy(options->difficulty, argv[i], 15);
            options->difficulty[15] = '\0';
            to_lower(options->difficulty);
            log_info("Difficulty set via command line: %s", options->difficulty);
        }
        else if (strcmp(argv[i], "--player") == 0 && i + 1 < argc) {
            i++;
            strncpy(options->player_name, argv[i], 31);
            options->player_name[31] = '\0';
            log_info("Player name set via command line: %s", options->player_name);
        }
        else if (strcmp(argv[i], "--version") == 0 || strcmp(argv[i], "-v") == 0) {
            printf("Russian Checkers v2.0\n");
            printf("Developed by: Anichkina Natalia, Smirnova Maria\n");
            printf("Group: 5131001/50601\n");
            printf("Year: 2026\n");
            exit(0);
        }
    }
}

void print_command_line_help() {
    printf("\n");
    printf("========================================================\n");
    printf("  RUSSIAN CHECKERS - Command Line Help\n");
    printf("========================================================\n\n");
    printf("Usage: checkers.exe [OPTIONS]\n\n");
    printf("Options:\n");
    printf("  --help, -h, /?      Show this help message\n");
    printf("  --version, -v       Show version information\n");
    printf("  --fullscreen, -f    Start in fullscreen mode\n");
    printf("  --mode MODE         Set game mode: pvp, pve, eve\n");
    printf("  --difficulty LEVEL  Set AI difficulty: easy, medium, hard\n");
    printf("  --player NAME       Set player name for records\n");
    printf("\n");
    printf("Examples:\n");
    printf("  checkers.exe --fullscreen --mode pve --difficulty hard\n");
    printf("  checkers.exe --player \"John\" --mode pvp\n");
    printf("  checkers.exe --help\n");
    printf("\n");
    printf("In-game controls:\n");
    printf("  Mouse click - Select and move pieces\n");
    printf("  R - Restart game\n");
    printf("  ESC - Back to menu\n");
    printf("  F1 - Open help\n");
    printf("  F11 - Toggle fullscreen\n");
    printf("\n");
    printf("========================================================\n");
}

void apply_command_line_options(void* gui_ptr, CommandLineOptions* options) {
    log_info("Applying command line options: fullscreen=%d, mode=%s, difficulty=%s, player=%s",
        options->fullscreen, options->mode, options->difficulty, options->player_name);
}