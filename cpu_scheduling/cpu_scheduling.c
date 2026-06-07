/**
 * @file cpu_scheduling.c
 * @brief CPU scheduling algorithm simulation
 *
 * Implements four classic CPU scheduling algorithms:
 * 1. FCFS (First Come First Serve)
 * 2. SJF (Shortest Job First)
 * 3. RR (Round Robin)
 * 4. Priority Scheduling
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "../common/utils.h"

#define MAX_PROCS   100
#define TIME_QUANTUM 2

typedef struct {
    int     pid;
    char    name[32];
    int     arrival_time;
    int     burst_time;
    int     priority;
    int     remaining_time;
    int     start_time;
    int     completion_time;
    int     waiting_time;
    int     turnaround_time;
    int     response_time;
    bool    completed;
    bool    started;
} Process;

typedef struct {
    int     time;
    int     pid;
    int     duration;
} GanttEntry;

static Process g_procs[MAX_PROCS];
static int     g_proc_count = 0;
static GanttEntry g_gantt[MAX_PROCS * 100];
static int     g_gantt_count = 0;

static void use_default_processes(void) {
    g_proc_count = 5;
    Process defaults[5] = {
        {1, "P1", 0, 5, 3, 5, -1, 0, 0, 0, -1, false, false},
        {2, "P2", 1, 3, 1, 3, -1, 0, 0, 0, -1, false, false},
        {3, "P3", 2, 8, 4, 8, -1, 0, 0, 0, -1, false, false},
        {4, "P4", 3, 2, 2, 2, -1, 0, 0, 0, -1, false, false},
        {5, "P5", 4, 4, 2, 4, -1, 0, 0, 0, -1, false, false}
    };
    memcpy(g_procs, defaults, sizeof(defaults));
    printf("  Using default test data (5 processes)\n");
    for (int i = 0; i < g_proc_count; i++) {
        printf("    %s: arrival=%d, burst=%d, priority=%d\n",
               g_procs[i].name, g_procs[i].arrival_time,
               g_procs[i].burst_time, g_procs[i].priority);
    }
}

static void input_processes(void) {
    printf("\n");
    print_line('=', 60);
    printf("  CPU Scheduling Algorithm Simulation - Process Input\n");
    print_line('=', 60);

    g_proc_count = safe_input_int("Enter process count (1-20): ");
    if (g_proc_count == -1) {
        use_default_processes();
        return;
    }
    if (g_proc_count < 1 || g_proc_count > 20) {
        printf("Process count out of range, defaulting to 5\n");
        g_proc_count = 5;
    }

    for (int i = 0; i < g_proc_count; i++) {
        printf("\n--- Process %d ---\n", i + 1);
        g_procs[i].pid = i + 1;
        printf("Process name: ");
        if (scanf("%s", g_procs[i].name) != 1) {
            use_default_processes();
            return;
        }
        int v = safe_input_int("Arrival time: ");
        if (v == -1) { use_default_processes(); return; }
        g_procs[i].arrival_time = v;
        v = safe_input_int("Burst time (execution time): ");
        if (v == -1) { use_default_processes(); return; }
        g_procs[i].burst_time = v;
        v = safe_input_int("Priority (smaller value = higher priority): ");
        if (v == -1) { use_default_processes(); return; }
        g_procs[i].priority = v;

        g_procs[i].remaining_time = g_procs[i].burst_time;
        g_procs[i].start_time = -1;
        g_procs[i].completion_time = 0;
        g_procs[i].waiting_time = 0;
        g_procs[i].turnaround_time = 0;
        g_procs[i].response_time = -1;
        g_procs[i].completed = false;
        g_procs[i].started = false;
    }
    getchar();
}

static void reset_processes(void) {
    for (int i = 0; i < g_proc_count; i++) {
        g_procs[i].remaining_time = g_procs[i].burst_time;
        g_procs[i].start_time = -1;
        g_procs[i].completion_time = 0;
        g_procs[i].waiting_time = 0;
        g_procs[i].turnaround_time = 0;
        g_procs[i].response_time = -1;
        g_procs[i].completed = false;
        g_procs[i].started = false;
    }
    g_gantt_count = 0;
}

static void print_process_table(void) {
    printf("\n");
    print_line('-', 70);
    printf("  %-6s %-10s %-8s %-8s %-8s %-8s %-8s %-8s\n",
           "PID", "Name", "Arrival", "Burst", "Start", "Finish", "Turnaround", "Waiting");
    print_line('-', 70);
    for (int i = 0; i < g_proc_count; i++) {
        Process* p = &g_procs[i];
        printf("  %-6d %-10s %-8d %-8d %-8d %-8d %-8d %-8d\n",
               p->pid, p->name, p->arrival_time, p->burst_time,
               p->start_time, p->completion_time,
               p->turnaround_time, p->waiting_time);
    }
    print_line('-', 70);
}

static void print_statistics(void) {
    double avg_turnaround = 0.0, avg_waiting = 0.0, avg_response = 0.0;
    int total_burst = 0;

    for (int i = 0; i < g_proc_count; i++) {
        avg_turnaround += g_procs[i].turnaround_time;
        avg_waiting += g_procs[i].waiting_time;
        if (g_procs[i].response_time >= 0)
            avg_response += g_procs[i].response_time;
        total_burst += g_procs[i].burst_time;
    }

    avg_turnaround /= g_proc_count;
    avg_waiting /= g_proc_count;
    avg_response /= g_proc_count;

    int makespan = 0;
    for (int i = 0; i < g_proc_count; i++)
        if (g_procs[i].completion_time > makespan)
            makespan = g_procs[i].completion_time;

    double cpu_util = (double)total_burst / makespan * 100.0;
    double throughput = (double)g_proc_count / makespan;

    printf("\n");
    print_line('=', 60);
    printf("  Scheduling Performance Statistics\n");
    print_line('=', 60);
    printf("  Average turnaround time:  %.2f\n", avg_turnaround);
    printf("  Average waiting time:     %.2f\n", avg_waiting);
    printf("  Average response time:    %.2f\n", avg_response);
    printf("  CPU utilization:          %.2f%%\n", cpu_util);
    printf("  Throughput:               %.4f processes/time unit\n", throughput);
    printf("  Total completion time:    %d\n", makespan);
    print_line('=', 60);
}

static void print_gantt_chart(void) {
    if (g_gantt_count == 0) return;

    printf("\n  Gantt Chart:\n");
    printf("  ");
    for (int i = 0; i < g_gantt_count; i++) {
        printf("| P%d ", g_gantt[i].pid);
    }
    printf("|\n");

    printf("  0");
    int current_time = 0;
    for (int i = 0; i < g_gantt_count; i++) {
        current_time += g_gantt[i].duration;
        printf("    %d", current_time);
    }
    printf("\n");
}

static void add_gantt_entry(int time, int pid, int duration) {
    if (g_gantt_count < MAX_PROCS * 100) {
        g_gantt[g_gantt_count].time = time;
        g_gantt[g_gantt_count].pid = pid;
        g_gantt[g_gantt_count].duration = duration;
        g_gantt_count++;
    }
}

static void fcfs_scheduling(void) {
    reset_processes();
    printf("\n");
    print_line('=', 60);
    printf("  FCFS First-Come-First-Served Scheduling\n");
    print_line('=', 60);

    for (int i = 0; i < g_proc_count - 1; i++) {
        for (int j = i + 1; j < g_proc_count; j++) {
            if (g_procs[j].arrival_time < g_procs[i].arrival_time) {
                Process tmp = g_procs[i];
                g_procs[i] = g_procs[j];
                g_procs[j] = tmp;
            }
        }
    }

    int current_time = 0;
    printf("\n  Scheduling process:\n");

    for (int i = 0; i < g_proc_count; i++) {
        Process* p = &g_procs[i];

        if (current_time < p->arrival_time) {
            current_time = p->arrival_time;
        }

        p->start_time = current_time;
        p->response_time = current_time - p->arrival_time;
        p->completion_time = current_time + p->burst_time;
        p->turnaround_time = p->completion_time - p->arrival_time;
        p->waiting_time = p->turnaround_time - p->burst_time;
        p->completed = true;

        printf("  Time %d: Process %s(P%d) starts, executes for %d time units\n",
               current_time, p->name, p->pid, p->burst_time);

        add_gantt_entry(current_time, p->pid, p->burst_time);
        current_time += p->burst_time;
    }

    print_gantt_chart();
    print_process_table();
    print_statistics();
}

static void sjf_scheduling(void) {
    reset_processes();
    printf("\n");
    print_line('=', 60);
    printf("  SJF Shortest Job First (Non-preemptive)\n");
    print_line('=', 60);

    int completed = 0;
    int current_time = 0;

    printf("\n  Scheduling process:\n");

    while (completed < g_proc_count) {
        int shortest_idx = -1;
        int shortest_burst = INT_MAX;

        for (int i = 0; i < g_proc_count; i++) {
            if (!g_procs[i].completed && g_procs[i].arrival_time <= current_time) {
                if (g_procs[i].burst_time < shortest_burst) {
                    shortest_burst = g_procs[i].burst_time;
                    shortest_idx = i;
                }
            }
        }

        if (shortest_idx == -1) {
            int next_arrival = INT_MAX;
            for (int i = 0; i < g_proc_count; i++) {
                if (!g_procs[i].completed && g_procs[i].arrival_time < next_arrival) {
                    next_arrival = g_procs[i].arrival_time;
                }
            }
            current_time = next_arrival;
            continue;
        }

        Process* p = &g_procs[shortest_idx];
        p->start_time = current_time;
        p->response_time = current_time - p->arrival_time;
        p->completion_time = current_time + p->burst_time;
        p->turnaround_time = p->completion_time - p->arrival_time;
        p->waiting_time = p->turnaround_time - p->burst_time;
        p->completed = true;

        printf("  Time %d: Process %s(P%d) starts, executes for %d time units\n",
               current_time, p->name, p->pid, p->burst_time);

        add_gantt_entry(current_time, p->pid, p->burst_time);
        current_time += p->burst_time;
        completed++;
    }

    print_gantt_chart();
    print_process_table();
    print_statistics();
}

static void rr_scheduling(int quantum) {
    reset_processes();
    printf("\n");
    print_line('=', 60);
    printf("  RR Round Robin Scheduling (quantum = %d)\n", quantum);
    print_line('=', 60);

    int* remaining = (int*)malloc(g_proc_count * sizeof(int));
    for (int i = 0; i < g_proc_count; i++) {
        remaining[i] = g_procs[i].burst_time;
    }

    int current_time = 0;
    int completed = 0;
    int* queue = (int*)malloc(g_proc_count * 100 * sizeof(int));
    int front = 0, rear = 0;
    bool* in_queue = (bool*)calloc(g_proc_count, sizeof(bool));

    printf("\n  Scheduling process:\n");

    for (int i = 0; i < g_proc_count; i++) {
        if (g_procs[i].arrival_time <= current_time) {
            queue[rear++] = i;
            in_queue[i] = true;
        }
    }

    while (completed < g_proc_count) {
        if (front == rear) {
            int next_arrival = INT_MAX;
            for (int i = 0; i < g_proc_count; i++) {
                if (remaining[i] > 0 && g_procs[i].arrival_time < next_arrival
                    && !in_queue[i]) {
                    next_arrival = g_procs[i].arrival_time;
                }
            }
            current_time = next_arrival;
            for (int i = 0; i < g_proc_count; i++) {
                if (remaining[i] > 0 && g_procs[i].arrival_time <= current_time
                    && !in_queue[i]) {
                    queue[rear++] = i;
                    in_queue[i] = true;
                }
            }
            continue;
        }

        int idx = queue[front++];
        in_queue[idx] = false;
        Process* p = &g_procs[idx];

        if (p->start_time == -1) {
            p->start_time = current_time;
            p->response_time = current_time - p->arrival_time;
        }

        int exec_time = (remaining[idx] < quantum) ? remaining[idx] : quantum;
        printf("  Time %d: Process %s(P%d) executes for %d time units (remaining %d)\n",
               current_time, p->name, p->pid, exec_time, remaining[idx] - exec_time);

        add_gantt_entry(current_time, p->pid, exec_time);
        remaining[idx] -= exec_time;
        current_time += exec_time;

        for (int i = 0; i < g_proc_count; i++) {
            if (remaining[i] > 0 && g_procs[i].arrival_time <= current_time
                && !in_queue[i] && i != idx) {
                queue[rear++] = i;
                in_queue[i] = true;
            }
        }

        if (remaining[idx] > 0) {
            queue[rear++] = idx;
            in_queue[idx] = true;
        } else {
            p->completion_time = current_time;
            p->turnaround_time = current_time - p->arrival_time;
            p->waiting_time = p->turnaround_time - p->burst_time;
            p->completed = true;
            completed++;
        }
    }

    free(remaining);
    free(queue);
    free(in_queue);

    print_gantt_chart();
    print_process_table();
    print_statistics();
}

static void priority_scheduling(void) {
    reset_processes();
    printf("\n");
    print_line('=', 60);
    printf("  Priority Scheduling (Non-preemptive, smaller value = higher priority)\n");
    print_line('=', 60);

    int completed = 0;
    int current_time = 0;

    printf("\n  Scheduling process:\n");

    while (completed < g_proc_count) {
        int highest_idx = -1;
        int highest_priority = INT_MAX;

        for (int i = 0; i < g_proc_count; i++) {
            if (!g_procs[i].completed && g_procs[i].arrival_time <= current_time) {
                if (g_procs[i].priority < highest_priority) {
                    highest_priority = g_procs[i].priority;
                    highest_idx = i;
                }
            }
        }

        if (highest_idx == -1) {
            int next_arrival = INT_MAX;
            for (int i = 0; i < g_proc_count; i++) {
                if (!g_procs[i].completed && g_procs[i].arrival_time < next_arrival) {
                    next_arrival = g_procs[i].arrival_time;
                }
            }
            current_time = next_arrival;
            continue;
        }

        Process* p = &g_procs[highest_idx];
        p->start_time = current_time;
        p->response_time = current_time - p->arrival_time;
        p->completion_time = current_time + p->burst_time;
        p->turnaround_time = p->completion_time - p->arrival_time;
        p->waiting_time = p->turnaround_time - p->burst_time;
        p->completed = true;

        printf("  Time %d: Process %s(P%d) starts, executes for %d time units [priority:%d]\n",
               current_time, p->name, p->pid, p->burst_time, p->priority);

        add_gantt_entry(current_time, p->pid, p->burst_time);
        current_time += p->burst_time;
        completed++;
    }

    print_gantt_chart();
    print_process_table();
    print_statistics();
}

static void run_all_comparisons(void) {
    printf("\n");
    print_line('=', 70);
    printf("  Four Scheduling Algorithms Comparison\n");
    print_line('=', 70);

    Process orig[MAX_PROCS];
    memcpy(orig, g_procs, sizeof(Process) * g_proc_count);

    double stats[4][4];

    fcfs_scheduling();
    double avg_wait = 0, avg_turn = 0;
    for (int i = 0; i < g_proc_count; i++) {
        avg_wait += g_procs[i].waiting_time;
        avg_turn += g_procs[i].turnaround_time;
    }
    stats[0][0] = avg_wait / g_proc_count;
    stats[0][1] = avg_turn / g_proc_count;
    int makespan = 0;
    for (int i = 0; i < g_proc_count; i++)
        if (g_procs[i].completion_time > makespan) makespan = g_procs[i].completion_time;
    stats[0][2] = makespan;
    stats[0][3] = (double)makespan;

    memcpy(g_procs, orig, sizeof(Process) * g_proc_count);

    sjf_scheduling();
    avg_wait = 0; avg_turn = 0;
    for (int i = 0; i < g_proc_count; i++) {
        avg_wait += g_procs[i].waiting_time;
        avg_turn += g_procs[i].turnaround_time;
    }
    stats[1][0] = avg_wait / g_proc_count;
    stats[1][1] = avg_turn / g_proc_count;
    makespan = 0;
    for (int i = 0; i < g_proc_count; i++)
        if (g_procs[i].completion_time > makespan) makespan = g_procs[i].completion_time;
    stats[1][2] = makespan;

    memcpy(g_procs, orig, sizeof(Process) * g_proc_count);

    rr_scheduling(TIME_QUANTUM);
    avg_wait = 0; avg_turn = 0;
    for (int i = 0; i < g_proc_count; i++) {
        avg_wait += g_procs[i].waiting_time;
        avg_turn += g_procs[i].turnaround_time;
    }
    stats[2][0] = avg_wait / g_proc_count;
    stats[2][1] = avg_turn / g_proc_count;
    makespan = 0;
    for (int i = 0; i < g_proc_count; i++)
        if (g_procs[i].completion_time > makespan) makespan = g_procs[i].completion_time;
    stats[2][2] = makespan;

    memcpy(g_procs, orig, sizeof(Process) * g_proc_count);

    priority_scheduling();
    avg_wait = 0; avg_turn = 0;
    for (int i = 0; i < g_proc_count; i++) {
        avg_wait += g_procs[i].waiting_time;
        avg_turn += g_procs[i].turnaround_time;
    }
    stats[3][0] = avg_wait / g_proc_count;
    stats[3][1] = avg_turn / g_proc_count;
    makespan = 0;
    for (int i = 0; i < g_proc_count; i++)
        if (g_procs[i].completion_time > makespan) makespan = g_procs[i].completion_time;
    stats[3][2] = makespan;

    memcpy(g_procs, orig, sizeof(Process) * g_proc_count);

    printf("\n");
    print_line('=', 70);
    printf("  Algorithm Comparison Table\n");
    print_line('=', 70);
    printf("  %-10s %-12s %-12s %-12s\n", "Algorithm", "Avg Waiting", "Avg Turnaround", "Makespan");
    print_line('-', 70);
    const char* names[] = {"FCFS", "SJF", "RR", "Priority"};
    for (int i = 0; i < 4; i++) {
        printf("  %-10s %-12.2f %-12.2f %-12.0f\n",
               names[i], stats[i][0], stats[i][1], stats[i][2]);
    }
    print_line('=', 70);

    printf("\n  Algorithm characteristics:\n");
    printf("  - FCFS:     Simplest, fair, but long average waiting time, convoy effect\n");
    printf("  - SJF:      Minimum average waiting time, but requires burst time prediction\n");
    printf("  - RR:       Good response time for time-sharing, high context switch overhead\n");
    printf("  - Priority: Urgent tasks first, but low-priority tasks may starve\n");
}

static void show_menu(void) {
    printf("\n");
    print_line('=', 60);
    printf("  CPU Scheduling Algorithm Simulator\n");
    print_line('=', 60);
    printf("  1. FCFS First-Come-First-Served\n");
    printf("  2. SJF Shortest Job First\n");
    printf("  3. RR Round Robin\n");
    printf("  4. Priority Scheduling\n");
    printf("  5. Run all comparisons\n");
    printf("  0. Exit\n");
    print_line('=', 60);
}

int main(void) {
    clear_screen();
    input_processes();

    while (1) {
        show_menu();
        int choice = safe_input_int("Select operation: ");

        if (choice == -1) {
            run_all_comparisons();
            return 0;
        }

        switch (choice) {
            case 1: fcfs_scheduling(); break;
            case 2: sjf_scheduling(); break;
            case 3: {
                int q = safe_input_int("Enter time quantum: ");
                if (q == -1) q = TIME_QUANTUM;
                rr_scheduling(q);
                break;
            }
            case 4: priority_scheduling(); break;
            case 5: run_all_comparisons(); break;
            case 0: printf("Goodbye!\n"); return 0;
            default: printf("Invalid selection!\n");
        }

        pause_for_input();
    }

    return 0;
}
