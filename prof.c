#ifdef PROFILING

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX_FUNCS 4000
#define MAX_DEPTH 1000

typedef struct {
    void* func_addr;
    double total_time;
    int call_count;
} FuncStat;

static FuncStat stats[MAX_FUNCS];
static int stats_count = 0;

static clock_t enter_times[MAX_DEPTH];
static int depth = 0;

static double global_session_time = 0.0;
static clock_t session_start_time;

void __cyg_profile_func_enter(void* this_fn, void* call_site) __attribute__((no_instrument_function));
void __cyg_profile_func_enter(void* this_fn, void* call_site) {
    (void)this_fn; (void)call_site;
    if (depth < MAX_DEPTH) {
        enter_times[depth] = clock();
        depth++;
    }
}

void __cyg_profile_func_exit(void* this_fn, void* call_site) __attribute__((no_instrument_function));
void __cyg_profile_func_exit(void* this_fn, void* call_site) {
    (void)call_site;
    depth--;
    if (depth >= 0 && depth < MAX_DEPTH) {
        double elapsed = (double)(clock() - enter_times[depth]) / CLOCKS_PER_SEC;

        int found = -1;
        for (int i = 0; i < stats_count; i++) {
            if (stats[i].func_addr == this_fn) { found = i; break; }
        }
        if (found == -1 && stats_count < MAX_FUNCS) {
            found = stats_count++;
            stats[found].func_addr = this_fn;
            stats[found].total_time = 0;
            stats[found].call_count = 0;
        }
        if (found != -1) {
            stats[found].total_time += elapsed;
            stats[found].call_count++;
        }
    }
}

void print_instrumentation_results(void) __attribute__((no_instrument_function));
void print_instrumentation_results(void) {
    global_session_time = (double)(clock() - session_start_time) / CLOCKS_PER_SEC;

    FILE* f = fopen("raw_profile.txt", "w");
    if (!f) return;

    fprintf(f, "TOTAL GAME TIME: %.2f seconds\n", global_session_time);
    fprintf(f, "=================================================\n");
    fprintf(f, "%-22s | %12s | %10s | %10s\n", "Address", "Time (sec)", "Calls", "%");
    fprintf(f, "=================================================\n");

    for (int i = 0; i < stats_count; i++) {
        double percent = (global_session_time > 0)
            ? (stats[i].total_time / global_session_time) * 100.0
            : 0.0;

        // ФИЛЬТР: Пропускаем функции, которые работали меньше 0.05% времени
        // и вызывались меньше 10 раз (это в основном системный шум)
        if (percent < 0.05 && stats[i].call_count < 10) {
            continue;
        }

        fprintf(f, "0x%016llx | %12.6f | %10d | %7.2f%%\n",
            (unsigned long long)stats[i].func_addr,
            stats[i].total_time,
            stats[i].call_count,
            percent);
    }
    fprintf(f, "=================================================\n");
    fclose(f);
}

static void print_and_exit(void) __attribute__((no_instrument_function));
static void print_and_exit(void) {
    print_instrumentation_results();
}

void init_profiler(void) __attribute__((no_instrument_function));
void init_profiler(void) {
    session_start_time = clock();
    atexit(print_and_exit);
}

#endif