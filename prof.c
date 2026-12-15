#ifdef PROFILING

#include <stdio.h>
#include <stdlib.h>

#define MAX_FUNCS 5000
#define MAX_DEPTH 2000
#define PROFILE_RUNS 100

typedef struct {
    void* func_addr;
    int call_count;
} FuncStat;

static FuncStat stats[MAX_FUNCS];
static int stats_count = 0;
static int depth = 0;

void __cyg_profile_func_enter(void* this_fn, void* call_site) __attribute__((no_instrument_function));
void __cyg_profile_func_enter(void* this_fn, void* call_site) {
    (void)this_fn; (void)call_site;
    if (depth < MAX_DEPTH) {
        depth++;
    }
}

void __cyg_profile_func_exit(void* this_fn, void* call_site) __attribute__((no_instrument_function));
void __cyg_profile_func_exit(void* this_fn, void* call_site) {
    (void)call_site;
    depth--;
    if (depth >= 0 && depth < MAX_DEPTH) {
        int found = -1;
        for (int i = 0; i < stats_count; i++) {
            if (stats[i].func_addr == this_fn) { found = i; break; }
        }
        if (found == -1 && stats_count < MAX_FUNCS) {
            found = stats_count++;
            stats[found].func_addr = this_fn;
            stats[found].call_count = 0;
        }
        if (found != -1) {
            stats[found].call_count++;
        }
    }
}

void print_instrumentation_results(void) __attribute__((no_instrument_function));
void print_instrumentation_results(void) {
    FILE* f = fopen("raw_profile.txt", "w");
    if (!f) return;

    fprintf(f, "=== CALL COUNTS (%d runs) ===\n", PROFILE_RUNS);
    fprintf(f, "=================================================\n");
    fprintf(f, "%-22s | %12s | %12s\n",
        "Address", "Avg Calls", "Total Calls");
    fprintf(f, "=================================================\n");

    for (int i = 0; i < stats_count; i++) {
        fprintf(f, "0x%016llx | %12.2f | %12d\n",
            (unsigned long long)stats[i].func_addr,
            (double)stats[i].call_count / PROFILE_RUNS,
            stats[i].call_count);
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
    atexit(print_and_exit);
}

#endif