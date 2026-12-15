#include "engine.h"
#include "ai.h"
#include <stdio.h>
#include <stdlib.h>

extern void init_profiler(void);
extern void init_game(Game_state* game);
extern void enable_ai_logging(int enable);

int main() {
    enable_ai_logging(0);
    srand(42);
    init_profiler();

    const int RUNS = 100;
    const int MOVES_PER_RUN = 40;

    printf("=== PROFILING BENCHMARK (%d runs x %d moves, Hard) ===\n",
        RUNS, MOVES_PER_RUN);

    for (int run = 0; run < RUNS; run++) {
        Game_state game;
        init_game(&game);

        Move moves[MAX_MOVES];
        int move_count;

        for (int i = 0; i < MOVES_PER_RUN; i++) {
            move_count = get_valid_moves(&game, moves, MAX_MOVES);
            if (move_count == 0) break;

            int is_white = (game.current_player == PLAYER_WHITE);
            BestMove best = find_best_move(&game, moves, move_count, 4, is_white);

            if (best.index != -1) {
                if (best.chain_len >= 1)
                    do_move(&game, best.chain, best.chain_len);
                else
                    do_move(&game, &moves[best.index], 1);
            }
        }
    }

    printf("=== FINISHED (%d runs). Profile saved. ===\n", RUNS);
    return 0;
}