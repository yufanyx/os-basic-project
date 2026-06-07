/**
 * @file producer_consumer.c
 * @brief Producer-Consumer problem simulation
 *
 * Uses POSIX threads and semaphores.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include "../common/utils.h"

#define BUFFER_SIZE     10
#define MAX_ITEMS       100

typedef struct {
    int     *buffer;
    int     capacity;
    int     in;
    int     out;
    int     count;

    sem_t   empty;
    sem_t   full;
    pthread_mutex_t mutex;

    int     total_produced;
    int     total_consumed;
    bool    done;
} PCContext;

typedef struct {
    int     id;
    int     produce_count;
    PCContext *ctx;
} ProducerArgs;

typedef struct {
    int     id;
    int     consume_count;
    PCContext *ctx;
} ConsumerArgs;

static void pc_init(PCContext* ctx, int capacity) {
    ctx->buffer = (int*)malloc(capacity * sizeof(int));
    ctx->capacity = capacity;
    ctx->in = 0;
    ctx->out = 0;
    ctx->count = 0;
    ctx->total_produced = 0;
    ctx->total_consumed = 0;
    ctx->done = false;

    sem_init(&ctx->empty, 0, capacity);
    sem_init(&ctx->full, 0, 0);
    pthread_mutex_init(&ctx->mutex, NULL);

    for (int i = 0; i < capacity; i++) ctx->buffer[i] = -1;
}

static void pc_destroy(PCContext* ctx) {
    free(ctx->buffer);
    sem_destroy(&ctx->empty);
    sem_destroy(&ctx->full);
    pthread_mutex_destroy(&ctx->mutex);
}

static void print_buffer(PCContext* ctx) {
    printf("  [Buffer] capacity=%d count=%d [", ctx->capacity, ctx->count);
    for (int i = 0; i < ctx->capacity; i++) {
        if (ctx->buffer[i] == -1)
            printf(" _");
        else
            printf(" %d", ctx->buffer[i]);
    }
    printf(" ]\n");
}

static void* producer_thread(void* arg) {
    ProducerArgs* pa = (ProducerArgs*)arg;
    PCContext* ctx = pa->ctx;

    for (int i = 0; i < pa->produce_count; i++) {
        int item = pa->id * 1000 + i;

        sem_wait(&ctx->empty);
        pthread_mutex_lock(&ctx->mutex);

        ctx->buffer[ctx->in] = item;
        ctx->in = (ctx->in + 1) % ctx->capacity;
        ctx->count++;
        ctx->total_produced++;

        printf("  [Producer-%d] Produced item %d into buffer\n", pa->id, item);
        print_buffer(ctx);

        pthread_mutex_unlock(&ctx->mutex);
        sem_post(&ctx->full);

        usleep(rand() % 500000);
    }

    printf("  [Producer-%d] Finished production\n", pa->id);
    free(pa);
    return NULL;
}

static void* consumer_thread(void* arg) {
    ConsumerArgs* ca = (ConsumerArgs*)arg;
    PCContext* ctx = ca->ctx;

    for (int i = 0; i < ca->consume_count; i++) {
        sem_wait(&ctx->full);
        pthread_mutex_lock(&ctx->mutex);

        int item = ctx->buffer[ctx->out];
        ctx->buffer[ctx->out] = -1;
        ctx->out = (ctx->out + 1) % ctx->capacity;
        ctx->count--;
        ctx->total_consumed++;

        printf("  [Consumer-%d] Consumed item %d from buffer\n", ca->id, item);
        print_buffer(ctx);

        pthread_mutex_unlock(&ctx->mutex);
        sem_post(&ctx->empty);

        usleep(rand() % 800000);
    }

    printf("  [Consumer-%d] Finished consumption\n", ca->id);
    free(ca);
    return NULL;
}

static void run_producer_consumer(int num_producers, int num_consumers,
                                   int items_per_producer, int items_per_consumer) {
    printf("\n");
    print_line('=', 70);
    printf("  Producer-Consumer Problem Simulation\n");
    print_line('=', 70);
    printf("  Producers: %d, each produces %d items\n", num_producers, items_per_producer);
    printf("  Consumers: %d, each consumes %d items\n", num_consumers, items_per_consumer);
    printf("  Buffer size: %d\n", BUFFER_SIZE);
    print_line('=', 70);

    PCContext ctx;
    pc_init(&ctx, BUFFER_SIZE);
    srand((unsigned)time(NULL));

    pthread_t* producers = (pthread_t*)malloc(num_producers * sizeof(pthread_t));
    pthread_t* consumers = (pthread_t*)malloc(num_consumers * sizeof(pthread_t));

    for (int i = 0; i < num_producers; i++) {
        ProducerArgs* pa = (ProducerArgs*)malloc(sizeof(ProducerArgs));
        pa->id = i + 1;
        pa->produce_count = items_per_producer;
        pa->ctx = &ctx;
        pthread_create(&producers[i], NULL, producer_thread, pa);
    }

    for (int i = 0; i < num_consumers; i++) {
        ConsumerArgs* ca = (ConsumerArgs*)malloc(sizeof(ConsumerArgs));
        ca->id = i + 1;
        ca->consume_count = items_per_consumer;
        ca->ctx = &ctx;
        pthread_create(&consumers[i], NULL, consumer_thread, ca);
    }

    for (int i = 0; i < num_producers; i++) {
        pthread_join(producers[i], NULL);
    }
    for (int i = 0; i < num_consumers; i++) {
        pthread_join(consumers[i], NULL);
    }

    printf("\n");
    print_line('=', 70);
    printf("  Producer-Consumer Simulation Complete\n");
    print_line('=', 70);
    printf("  Total produced: %d\n", ctx.total_produced);
    printf("  Total consumed: %d\n", ctx.total_consumed);
    printf("  Buffer remaining: %d\n", ctx.count);
    print_line('=', 70);

    pc_destroy(&ctx);
    free(producers);
    free(consumers);
}

int main(void) {
    printf("\n");
    print_line('=', 60);
    printf("  Producer-Consumer Problem\n");
    print_line('=', 60);
    printf("\n  Select mode:\n");
    printf("  1. Quick demo (2 producers x5, 2 consumers x5)\n");
    printf("  2. Custom parameters\n");
    printf("  0. Exit\n");
    print_line('=', 60);

    int mode = safe_input_int("Select: ");

    if (mode == -1 || mode == 1) {
        run_producer_consumer(2, 2, 5, 5);
    } else if (mode == 2) {
        int np = safe_input_int("Number of producers: ");
        int nc = safe_input_int("Number of consumers: ");
        int ip = safe_input_int("Items per producer: ");
        int ic = safe_input_int("Items per consumer: ");
        if (np == -1 || nc == -1 || ip == -1 || ic == -1) {
            run_producer_consumer(2, 2, 5, 5);
        } else {
            run_producer_consumer(np, nc, ip, ic);
        }
    } else {
        return 0;
    }

    return 0;
}
