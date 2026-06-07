/**
 * @file partition_alloc.c
 * @brief Dynamic partition allocation simulation (FF + BF)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "../common/utils.h"

#define MAX_PARTITIONS  100
#define MEMORY_SIZE     1024

typedef enum {
    PARTITION_FREE,
    PARTITION_ALLOCATED
} PartitionState;

typedef struct {
    int     id;
    int     start_addr;
    int     size;
    PartitionState state;
    char    process_name[32];
} Partition;

static Partition g_partitions[MAX_PARTITIONS];
static int       g_part_count = 0;
static int       g_next_id = 1;

static void init_memory(void) {
    g_part_count = 1;
    g_next_id = 1;
    g_partitions[0].id = g_next_id++;
    g_partitions[0].start_addr = 0;
    g_partitions[0].size = MEMORY_SIZE;
    g_partitions[0].state = PARTITION_FREE;
    strcpy(g_partitions[0].process_name, "FREE");
}

static void print_memory_map(void) {
    printf("\n");
    print_line('-', 65);
    printf("  %-6s %-12s %-10s %-10s %-12s\n",
           "ID", "Start", "Size", "State", "Process");
    print_line('-', 65);

    for (int i = 0; i < g_part_count; i++) {
        printf("  %-6d %-12d %-10d %-10s %-12s\n",
               g_partitions[i].id,
               g_partitions[i].start_addr,
               g_partitions[i].size,
               g_partitions[i].state == PARTITION_FREE ? "Free" : "Allocated",
               g_partitions[i].process_name);
    }
    print_line('-', 65);

    printf("  Memory map [0 - %d]:\n  ", MEMORY_SIZE);
    for (int i = 0; i < g_part_count; i++) {
        int blocks = g_partitions[i].size / 32;
        if (blocks < 1) blocks = 1;
        if (blocks > 20) blocks = 20;
        for (int j = 0; j < blocks; j++) {
            printf("%s", g_partitions[i].state == PARTITION_FREE ? "░" : "█");
        }
    }
    printf("\n  ░=Free  █=Allocated\n");
}

static void merge_free_partitions(void) {
    for (int i = 0; i < g_part_count - 1; i++) {
        if (g_partitions[i].state == PARTITION_FREE &&
            g_partitions[i+1].state == PARTITION_FREE) {
            g_partitions[i].size += g_partitions[i+1].size;
            for (int j = i + 1; j < g_part_count - 1; j++) {
                g_partitions[j] = g_partitions[j+1];
            }
            g_part_count--;
            i--;
        }
    }
}

static int get_total_free(void) {
    int total = 0;
    for (int i = 0; i < g_part_count; i++) {
        if (g_partitions[i].state == PARTITION_FREE)
            total += g_partitions[i].size;
    }
    return total;
}

static int get_free_partitions_count(void) {
    int count = 0;
    for (int i = 0; i < g_part_count; i++) {
        if (g_partitions[i].state == PARTITION_FREE) count++;
    }
    return count;
}

static void print_memory_stats(void) {
    int total_free = get_total_free();
    int free_parts = get_free_partitions_count();
    int used = MEMORY_SIZE - total_free;

    printf("\n");
    print_line('=', 60);
    printf("  Memory Statistics\n");
    print_line('=', 60);
    printf("  Total memory:     %d\n", MEMORY_SIZE);
    printf("  Used:             %d (%.1f%%)\n", used, (double)used / MEMORY_SIZE * 100.0);
    printf("  Free:             %d (%.1f%%)\n", total_free, (double)total_free / MEMORY_SIZE * 100.0);
    printf("  Free partitions:  %d\n", free_parts);
    print_line('=', 60);
}

static bool first_fit_allocate(const char* name, int size) {
    for (int i = 0; i < g_part_count; i++) {
        if (g_partitions[i].state == PARTITION_FREE && g_partitions[i].size >= size) {
            int remaining = g_partitions[i].size - size;

            g_partitions[i].state = PARTITION_ALLOCATED;
            g_partitions[i].size = size;
            strcpy(g_partitions[i].process_name, name);

            if (remaining > 0) {
                for (int j = g_part_count; j > i + 1; j--) {
                    g_partitions[j] = g_partitions[j-1];
                }
                g_partitions[i+1].id = g_next_id++;
                g_partitions[i+1].start_addr = g_partitions[i].start_addr + size;
                g_partitions[i+1].size = remaining;
                g_partitions[i+1].state = PARTITION_FREE;
                strcpy(g_partitions[i+1].process_name, "FREE");
                g_part_count++;
            }

            printf("  [First Fit] Allocated %d bytes to '%s' at address %d\n",
                   size, name, g_partitions[i].start_addr);
            return true;
        }
    }
    printf("  [First Fit] Allocation failed: no large enough free partition\n");
    return false;
}

static bool best_fit_allocate(const char* name, int size) {
    int best_idx = -1;
    int best_size = INT_MAX;

    for (int i = 0; i < g_part_count; i++) {
        if (g_partitions[i].state == PARTITION_FREE && g_partitions[i].size >= size) {
            if (g_partitions[i].size < best_size) {
                best_size = g_partitions[i].size;
                best_idx = i;
            }
        }
    }

    if (best_idx == -1) {
        printf("  [Best Fit] Allocation failed: no large enough free partition\n");
        return false;
    }

    int remaining = g_partitions[best_idx].size - size;

    g_partitions[best_idx].state = PARTITION_ALLOCATED;
    g_partitions[best_idx].size = size;
    strcpy(g_partitions[best_idx].process_name, name);

    if (remaining > 0) {
        for (int j = g_part_count; j > best_idx + 1; j--) {
            g_partitions[j] = g_partitions[j-1];
        }
        g_partitions[best_idx+1].id = g_next_id++;
        g_partitions[best_idx+1].start_addr = g_partitions[best_idx].start_addr + size;
        g_partitions[best_idx+1].size = remaining;
        g_partitions[best_idx+1].state = PARTITION_FREE;
        strcpy(g_partitions[best_idx+1].process_name, "FREE");
        g_part_count++;
    }

    printf("  [Best Fit] Allocated %d bytes to '%s' at address %d\n",
           size, name, g_partitions[best_idx].start_addr);
    return true;
}

static bool free_partition(const char* name) {
    for (int i = 0; i < g_part_count; i++) {
        if (g_partitions[i].state == PARTITION_ALLOCATED &&
            strcmp(g_partitions[i].process_name, name) == 0) {
            g_partitions[i].state = PARTITION_FREE;
            strcpy(g_partitions[i].process_name, "FREE");
            printf("  Freed partition of '%s' (ID=%d, size=%d)\n",
                   name, g_partitions[i].id, g_partitions[i].size);
            merge_free_partitions();
            return true;
        }
    }
    printf("  Free failed: process '%s' not found\n", name);
    return false;
}

static void demo_first_fit(void) {
    init_memory();
    printf("\n");
    print_line('=', 60);
    printf("  First Fit Allocation Demo\n");
    print_line('=', 60);
    print_memory_map();

    printf("\n  Sequence: alloc A(200), alloc B(300), free A, alloc C(150)\n\n");

    first_fit_allocate("A", 200);
    print_memory_map();

    first_fit_allocate("B", 300);
    print_memory_map();

    free_partition("A");
    print_memory_map();

    first_fit_allocate("C", 150);
    print_memory_map();

    print_memory_stats();
}

static void demo_best_fit(void) {
    init_memory();
    printf("\n");
    print_line('=', 60);
    printf("  Best Fit Allocation Demo\n");
    print_line('=', 60);
    print_memory_map();

    printf("\n  Sequence: alloc A(200), alloc B(300), free A, alloc C(150)\n\n");

    best_fit_allocate("A", 200);
    print_memory_map();

    best_fit_allocate("B", 300);
    print_memory_map();

    free_partition("A");
    print_memory_map();

    best_fit_allocate("C", 150);
    print_memory_map();

    print_memory_stats();
}

static void interactive_mode(int algorithm) {
    init_memory();
    const char* alg_name = (algorithm == 1) ? "First Fit" : "Best Fit";

    printf("\n");
    print_line('=', 60);
    printf("  %s - Interactive Mode\n", alg_name);
    print_line('=', 60);
    print_memory_map();

    while (1) {
        printf("\n");
        print_line('-', 50);
        printf("  1. Allocate memory\n");
        printf("  2. Free memory\n");
        printf("  3. Show memory status\n");
        printf("  0. Back\n");
        print_line('-', 50);

        int choice = safe_input_int("Select operation: ");

        if (choice == 1) {
            char name[32];
            printf("Enter process name: ");
            scanf("%s", name);
            int size = safe_input_int("Enter allocation size: ");
            if (algorithm == 1)
                first_fit_allocate(name, size);
            else
                best_fit_allocate(name, size);
            print_memory_map();
        } else if (choice == 2) {
            char name[32];
            printf("Enter process name to free: ");
            scanf("%s", name);
            free_partition(name);
            print_memory_map();
        } else if (choice == 3) {
            print_memory_map();
            print_memory_stats();
        } else if (choice == 0) {
            break;
        } else {
            printf("Invalid selection!\n");
        }
    }
}

int main(void) {
    while (1) {
        printf("\n");
        print_line('=', 60);
        printf("  Dynamic Partition Allocation Simulator\n");
        print_line('=', 60);
        printf("  1. First Fit Demo\n");
        printf("  2. Best Fit Demo\n");
        printf("  3. First Fit Interactive\n");
        printf("  4. Best Fit Interactive\n");
        printf("  0. Exit\n");
        print_line('=', 60);

        int choice = safe_input_int("Select: ");

        if (choice == -1) {
            demo_first_fit();
            demo_best_fit();
            return 0;
        }

        switch (choice) {
            case 1: demo_first_fit(); pause_for_input(); break;
            case 2: demo_best_fit(); pause_for_input(); break;
            case 3: interactive_mode(1); break;
            case 4: interactive_mode(2); break;
            case 0: printf("Goodbye!\n"); return 0;
            default: printf("Invalid selection!\n");
        }
    }

    return 0;
}
