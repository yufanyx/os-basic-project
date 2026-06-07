/**
 * @file philosopher.c
 * @brief Dining Philosophers problem simulation
 *
 * Deadlock avoidance by limiting concurrent diners.
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include "../common/utils.h"

#define NUM_PHILOSOPHERS    5
#define MAX_EATING          3

typedef enum {
    STATE_THINKING,
    STATE_HUNGRY,
    STATE_EATING
} PhilState;

typedef struct {
    int             id;
    PhilState       state;
    int             eat_count;
    pthread_mutex_t* left_fork;
    pthread_mutex_t* right_fork;
    sem_t*          room;
    pthread_mutex_t* state_mutex;
} Philosopher;

static pthread_mutex_t forks[NUM_PHILOSOPHERS];
static sem_t room;
static pthread_mutex_t print_mutex;
static Philosopher philosophers[NUM_PHILOSOPHERS];

static void print_state(int id, const char* action) {
    pthread_mutex_lock(&print_mutex);
    const char* states[] = {"Thinking", "Hungry", "Eating"};
    printf("  [Philosopher-%d] %s [state:%s]\n", id + 1, action, states[philosophers[id].state]);
    pthread_mutex_unlock(&print_mutex);
}

static void* philosopher_thread(void* arg) {
    Philosopher* p = (Philosopher*)arg;
    int id = p->id;

    for (int i = 0; i < MAX_EATING; i++) {
        p->state = STATE_THINKING;
        print_state(id, "Thinking...");
        usleep(rand() % 500000 + 100000);

        p->state = STATE_HUNGRY;
        print_state(id, "Hungry, preparing to pick up forks");

        sem_wait(p->room);

        pthread_mutex_lock(p->left_fork);
        print_state(id, "Picked up left fork");
        usleep(100000);

        pthread_mutex_lock(p->right_fork);
        print_state(id, "Picked up right fork, started eating");

        p->state = STATE_EATING;
        p->eat_count++;
        usleep(rand() % 300000 + 200000);

        pthread_mutex_unlock(p->right_fork);
        pthread_mutex_unlock(p->left_fork);
        print_state(id, "Put down forks, finished eating");

        sem_post(p->room);
    }

    pthread_mutex_lock(&print_mutex);
    printf("  [Philosopher-%d] Finished all meals (%d times), back to thinking...\n", id + 1, p->eat_count);
    pthread_mutex_unlock(&print_mutex);

    return NULL;
}

static void run_philosophers(void) {
    printf("\n");
    print_line('=', 70);
    printf("  Dining Philosophers Problem Simulation\n");
    print_line('=', 70);
    printf("  Philosophers: %d\n", NUM_PHILOSOPHERS);
    printf("  Meals per philosopher: %d\n", MAX_EATING);
    printf("  Deadlock avoidance: limit concurrent diners to %d\n", NUM_PHILOSOPHERS - 1);
    print_line('=', 70);

    srand((unsigned)time(NULL));

    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        pthread_mutex_init(&forks[i], NULL);
    }
    pthread_mutex_init(&print_mutex, NULL);
    sem_init(&room, 0, NUM_PHILOSOPHERS - 1);

    pthread_t threads[NUM_PHILOSOPHERS];
    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        philosophers[i].id = i;
        philosophers[i].state = STATE_THINKING;
        philosophers[i].eat_count = 0;
        philosophers[i].left_fork = &forks[i];
        philosophers[i].right_fork = &forks[(i + 1) % NUM_PHILOSOPHERS];
        philosophers[i].room = &room;
        philosophers[i].state_mutex = &print_mutex;

        pthread_create(&threads[i], NULL, philosopher_thread, &philosophers[i]);
    }

    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("\n");
    print_line('=', 70);
    printf("  Dining Philosophers Simulation Complete\n");
    print_line('=', 70);
    int total_eaten = 0;
    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        printf("  Philosopher-%d ate %d times\n", i + 1, philosophers[i].eat_count);
        total_eaten += philosophers[i].eat_count;
    }
    printf("  Total meals: %d\n", total_eaten);
    print_line('=', 70);

    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        pthread_mutex_destroy(&forks[i]);
    }
    pthread_mutex_destroy(&print_mutex);
    sem_destroy(&room);
}

int main(void) {
    printf("\n");
    print_line('=', 60);
    printf("  Dining Philosophers Problem\n");
    print_line('=', 60);
    printf("\n  Press Enter to start simulation...");
    getchar();

    run_philosophers();

    printf("\n  Simulation complete!\n");
    return 0;
}
