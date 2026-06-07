/**
 * @file page_replacement.c
 * @brief Page replacement algorithm simulation (FIFO + LRU)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "../common/utils.h"

#define MAX_FRAMES  20
#define MAX_PAGES   1000

typedef struct {
    int     page_num;
    int     frame_idx;
    int     load_time;
    int     last_used;
    bool    valid;
} PageEntry;

typedef struct {
    int     frames[MAX_FRAMES];
    int     frame_count;
    int     page_faults;
    int     access_count;
    int     current_time;
} PageSystem;

static int g_access_seq[MAX_PAGES];
static int g_access_len = 0;

static void input_access_sequence(void) {
    printf("\n");
    print_line('=', 60);
    printf("  Page Replacement - Input Access Sequence\n");
    print_line('=', 60);

    printf("Enter sequence length (1-100): ");
    scanf("%d", &g_access_len);
    if (g_access_len < 1 || g_access_len > 100) {
        printf("Length out of range, using default 12\n");
        g_access_len = 12;
    }

    printf("Enter %d page numbers (space-separated):\n", g_access_len);
    for (int i = 0; i < g_access_len; i++) {
        scanf("%d", &g_access_seq[i]);
    }
    getchar();
}

static void use_default_sequence(void) {
    int def[] = {7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1};
    g_access_len = sizeof(def) / sizeof(def[0]);
    memcpy(g_access_seq, def, sizeof(def));
    printf("\n  Using default access sequence: ");
    for (int i = 0; i < g_access_len; i++) printf("%d ", g_access_seq[i]);
    printf("\n");
}

static void init_system(PageSystem* sys, int frame_count) {
    sys->frame_count = frame_count;
    sys->page_faults = 0;
    sys->access_count = 0;
    sys->current_time = 0;
    for (int i = 0; i < MAX_FRAMES; i++) {
        sys->frames[i] = -1;
    }
}

static void print_frames(PageSystem* sys) {
    printf(" [");
    for (int i = 0; i < sys->frame_count; i++) {
        if (sys->frames[i] == -1)
            printf(" -");
        else
            printf(" %d", sys->frames[i]);
    }
    printf(" ]");
}

static bool find_page(PageSystem* sys, int page) {
    for (int i = 0; i < sys->frame_count; i++) {
        if (sys->frames[i] == page) return true;
    }
    return false;
}

static void fifo_replacement(int frame_count) {
    PageSystem sys;
    init_system(&sys, frame_count);
    int* load_times = (int*)calloc(frame_count, sizeof(int));

    printf("\n");
    print_line('=', 70);
    printf("  FIFO Page Replacement (frames=%d)\n", frame_count);
    print_line('=', 70);
    printf("  Access sequence: ");
    for (int i = 0; i < g_access_len; i++) printf("%d ", g_access_seq[i]);
    printf("\n\n");

    for (int i = 0; i < g_access_len; i++) {
        int page = g_access_seq[i];
        sys.current_time++;
        sys.access_count++;

        printf("  Access %d:", page);

        if (find_page(&sys, page)) {
            printf(" Hit!");
            print_frames(&sys);
            printf("\n");
            continue;
        }

        sys.page_faults++;
        printf(" Fault!");

        int empty_frame = -1;
        for (int j = 0; j < sys.frame_count; j++) {
            if (sys.frames[j] == -1) {
                empty_frame = j;
                break;
            }
        }

        if (empty_frame != -1) {
            sys.frames[empty_frame] = page;
            load_times[empty_frame] = sys.current_time;
        } else {
            int oldest = 0;
            for (int j = 1; j < sys.frame_count; j++) {
                if (load_times[j] < load_times[oldest]) oldest = j;
            }
            printf(" Evict %d", sys.frames[oldest]);
            sys.frames[oldest] = page;
            load_times[oldest] = sys.current_time;
        }

        print_frames(&sys);
        printf("\n");
    }

    printf("\n");
    print_line('=', 70);
    printf("  FIFO Statistics\n");
    print_line('=', 70);
    printf("  Total accesses:    %d\n", sys.access_count);
    printf("  Page faults:       %d\n", sys.page_faults);
    printf("  Hits:              %d\n", sys.access_count - sys.page_faults);
    printf("  Fault rate:        %.2f%%\n", (double)sys.page_faults / sys.access_count * 100.0);
    printf("  Hit rate:          %.2f%%\n", (double)(sys.access_count - sys.page_faults) / sys.access_count * 100.0);
    print_line('=', 70);

    free(load_times);
}

static void lru_replacement(int frame_count) {
    PageSystem sys;
    init_system(&sys, frame_count);
    int* last_used = (int*)calloc(frame_count, sizeof(int));

    printf("\n");
    print_line('=', 70);
    printf("  LRU Page Replacement (frames=%d)\n", frame_count);
    print_line('=', 70);
    printf("  Access sequence: ");
    for (int i = 0; i < g_access_len; i++) printf("%d ", g_access_seq[i]);
    printf("\n\n");

    for (int i = 0; i < g_access_len; i++) {
        int page = g_access_seq[i];
        sys.current_time++;
        sys.access_count++;

        printf("  Access %d:", page);

        int found_idx = -1;
        for (int j = 0; j < sys.frame_count; j++) {
            if (sys.frames[j] == page) {
                found_idx = j;
                break;
            }
        }

        if (found_idx != -1) {
            last_used[found_idx] = sys.current_time;
            printf(" Hit!");
            print_frames(&sys);
            printf("\n");
            continue;
        }

        sys.page_faults++;
        printf(" Fault!");

        int empty_frame = -1;
        for (int j = 0; j < sys.frame_count; j++) {
            if (sys.frames[j] == -1) {
                empty_frame = j;
                break;
            }
        }

        if (empty_frame != -1) {
            sys.frames[empty_frame] = page;
            last_used[empty_frame] = sys.current_time;
        } else {
            int lru = 0;
            for (int j = 1; j < sys.frame_count; j++) {
                if (last_used[j] < last_used[lru]) lru = j;
            }
            printf(" Evict %d", sys.frames[lru]);
            sys.frames[lru] = page;
            last_used[lru] = sys.current_time;
        }

        print_frames(&sys);
        printf("\n");
    }

    printf("\n");
    print_line('=', 70);
    printf("  LRU Statistics\n");
    print_line('=', 70);
    printf("  Total accesses:    %d\n", sys.access_count);
    printf("  Page faults:       %d\n", sys.page_faults);
    printf("  Hits:              %d\n", sys.access_count - sys.page_faults);
    printf("  Fault rate:        %.2f%%\n", (double)sys.page_faults / sys.access_count * 100.0);
    printf("  Hit rate:          %.2f%%\n", (double)(sys.access_count - sys.page_faults) / sys.access_count * 100.0);
    print_line('=', 70);

    free(last_used);
}

static void compare_algorithms(int frame_count) {
    printf("\n");
    print_line('=', 70);
    printf("  FIFO vs LRU Comparison (frames=%d)\n", frame_count);
    print_line('=', 70);

    PageSystem sys_fifo;
    init_system(&sys_fifo, frame_count);
    int* load_times = (int*)calloc(frame_count, sizeof(int));

    for (int i = 0; i < g_access_len; i++) {
        int page = g_access_seq[i];
        sys_fifo.current_time++;
        sys_fifo.access_count++;

        if (find_page(&sys_fifo, page)) continue;

        sys_fifo.page_faults++;
        int empty = -1;
        for (int j = 0; j < frame_count; j++) {
            if (sys_fifo.frames[j] == -1) { empty = j; break; }
        }
        if (empty != -1) {
            sys_fifo.frames[empty] = page;
            load_times[empty] = sys_fifo.current_time;
        } else {
            int oldest = 0;
            for (int j = 1; j < frame_count; j++)
                if (load_times[j] < load_times[oldest]) oldest = j;
            sys_fifo.frames[oldest] = page;
            load_times[oldest] = sys_fifo.current_time;
        }
    }
    free(load_times);

    PageSystem sys_lru;
    init_system(&sys_lru, frame_count);
    int* last_used = (int*)calloc(frame_count, sizeof(int));

    for (int i = 0; i < g_access_len; i++) {
        int page = g_access_seq[i];
        sys_lru.current_time++;
        sys_lru.access_count++;

        int found = -1;
        for (int j = 0; j < frame_count; j++)
            if (sys_lru.frames[j] == page) { found = j; break; }

        if (found != -1) {
            last_used[found] = sys_lru.current_time;
            continue;
        }

        sys_lru.page_faults++;
        int empty = -1;
        for (int j = 0; j < frame_count; j++) {
            if (sys_lru.frames[j] == -1) { empty = j; break; }
        }
        if (empty != -1) {
            sys_lru.frames[empty] = page;
            last_used[empty] = sys_lru.current_time;
        } else {
            int lru = 0;
            for (int j = 1; j < frame_count; j++)
                if (last_used[j] < last_used[lru]) lru = j;
            sys_lru.frames[lru] = page;
            last_used[lru] = sys_lru.current_time;
        }
    }
    free(last_used);

    printf("\n  %-10s %-12s %-12s %-12s\n", "Algorithm", "Faults", "Hits", "Fault Rate");
    print_line('-', 50);
    printf("  %-10s %-12d %-12d %-12.2f%%\n", "FIFO",
           sys_fifo.page_faults, sys_fifo.access_count - sys_fifo.page_faults,
           (double)sys_fifo.page_faults / sys_fifo.access_count * 100.0);
    printf("  %-10s %-12d %-12d %-12.2f%%\n", "LRU",
           sys_lru.page_faults, sys_lru.access_count - sys_lru.page_faults,
           (double)sys_lru.page_faults / sys_lru.access_count * 100.0);
    print_line('=', 50);

    printf("\n  Characteristics:\n");
    printf("  - FIFO: Simple, queue-based, may cause Belady's anomaly\n");
    printf("  - LRU:  Uses locality, usually better than FIFO, higher overhead\n");
    printf("  - Approximate LRU (e.g., Clock) is more common in practice\n");
}

static void show_menu(void) {
    printf("\n");
    print_line('=', 60);
    printf("  Page Replacement Algorithm Simulator\n");
    print_line('=', 60);
    printf("  1. Manual input access sequence\n");
    printf("  2. Use default access sequence\n");
    printf("  0. Back\n");
    print_line('=', 60);
}

int main(void) {
    int has_seq = 0;

    while (1) {
        show_menu();
        int choice = safe_input_int("Select: ");

        if (choice == -1) {
            use_default_sequence();
            has_seq = 1;
            break;
        } else if (choice == 1) {
            input_access_sequence();
            has_seq = 1;
        } else if (choice == 2) {
            use_default_sequence();
            has_seq = 1;
        } else if (choice == 0) {
            if (!has_seq) return 0;
            break;
        } else {
            printf("Invalid selection!\n");
            continue;
        }
        break;
    }

    int frame_count = safe_input_int("Enter number of physical frames (1-10): ");
    if (frame_count < 1 || frame_count > 10) {
        printf("Frame count out of range, using default 3\n");
        frame_count = 3;
    }

    while (1) {
        printf("\n");
        print_line('=', 60);
        printf("  Page Replacement Algorithm Selection\n");
        print_line('=', 60);
        printf("  1. FIFO First-In-First-Out\n");
        printf("  2. LRU Least Recently Used\n");
        printf("  3. FIFO vs LRU Comparison\n");
        printf("  0. Exit\n");
        print_line('=', 60);

        int alg = safe_input_int("Select: ");
        if (alg == -1) {
            fifo_replacement(frame_count);
            lru_replacement(frame_count);
            compare_algorithms(frame_count);
            return 0;
        }
        switch (alg) {
            case 1: fifo_replacement(frame_count); break;
            case 2: lru_replacement(frame_count); break;
            case 3: compare_algorithms(frame_count); break;
            case 0: printf("Goodbye!\n"); return 0;
            default: printf("Invalid selection!\n");
        }

        pause_for_input();
    }

    return 0;
}
