#include "gui.h"
#include "gui_menu.h"
#include "utils.h"
#include "engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

#ifdef PROFILING
void init_profiler(void);
#endif

static clock_t session_start;

static void print_game_time(void) {
    double session_time = (double)(clock() - session_start) / CLOCKS_PER_SEC;
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════════════╗\n");
    printf("║                      Thank you for playing!                       ║\n");
    printf("║                                                                    ║\n");
    printf("║  TOTAL GAME TIME: %.2f seconds                                    ║\n", session_time);
    printf("║                                                                    ║\n");
    printf("║  Game logs saved to: games.log                                    ║\n");
    printf("║  Debug logs saved to: debug.log                                   ║\n");
    printf("║  Player records saved to: records.txt                             ║\n");
    printf("╚═══════════════════════════════════════════════════════════════════╝\n");
    printf("\n");
}

static void setup_console(void) {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif
}

static void print_banner(void) {
    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════════════╗\n");
    printf("║                    RUSSIAN CHECKERS GAME                          ║\n");
    printf("║                              v2.0                                 ║\n");
    printf("╠═══════════════════════════════════════════════════════════════════╣\n");
    printf("║  Developers:  Anichkina Natalia, Smirnova Maria                   ║\n");
    printf("║  Group:       5131001/50601                                       ║\n");
    printf("║  University:  Saint Petersburg Polytechnic University             ║\n");
    printf("║  Year:        2026                                                ║\n");
    printf("╠═══════════════════════════════════════════════════════════════════╣\n");
    printf("║  Controls:                                                         ║\n");
    printf("║    Mouse    - Select and move pieces                              ║\n");
    printf("║    R        - Restart game                                        ║\n");
    printf("║    ESC      - Back to menu                                        ║\n");
    printf("║    F1       - Open help                                           ║\n");
    printf("║    F11      - Toggle fullscreen                                   ║\n");
    printf("╠═══════════════════════════════════════════════════════════════════╣\n");
    printf("║  Use --help for command line options                              ║\n");
    printf("╚═══════════════════════════════════════════════════════════════════╝\n");
    printf("\n");
}

static int check_sdl_libraries(void) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("ERROR: Failed to initialize SDL2: %s\n", SDL_GetError());
        return -1;
    }
    SDL_Quit();

    if (TTF_Init() != 0) {
        printf("ERROR: Failed to initialize SDL2_ttf: %s\n", TTF_GetError());
        printf("Make sure SDL2_ttf.dll is in the same directory as the executable\n");
        return -1;
    }
    TTF_Quit();

    return 0;
}

int main(int argc, char* argv[]) {
#ifdef PROFILING
    init_profiler();
#endif

    session_start = clock();
    atexit(print_game_time);

    setup_console();

    CommandLineOptions cmd_options;
    parse_command_line_args(argc, argv, &cmd_options);

    if (cmd_options.show_help) {
        print_command_line_help();
        return 0;
    }

    print_banner();

    if (check_sdl_libraries() != 0) {
        printf("\nPress Enter to exit...\n");
        getchar();
        return 1;
    }

    GUI_State gui;
    if (gui_init(&gui, argc, argv) != 0) {
        printf("ERROR: Failed to initialize GUI\n");
        return 1;
    }

    apply_command_line_options(&gui, &cmd_options);

    gui_run(&gui);

    gui_destroy(&gui);
    return 0;
}