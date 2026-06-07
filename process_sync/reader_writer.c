/**
 * @file reader_writer.c
 * @brief Reader-Writer problem simulation (reader priority)
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include "../common/utils.h"

#define MAX_READERS     10
#define MAX_WRITERS     5

typedef struct {
    int         data;
    int         reader_count;
    pthread_mutex_t mutex;
    sem_t       rw_mutex;
    int         total_reads;
    int         total_writes;
} RWContext;

typedef struct {
    int         id;
    int         read_count;
    RWContext   *ctx;
} ReaderArgs;

typedef struct {
    int         id;
    int         write_count;
    RWContext   *ctx;
} WriterArgs;

static void rw_init(RWContext* ctx, int initial_data) {
    ctx->data = initial_data;
    ctx->reader_count = 0;
    ctx->total_reads = 0;
    ctx->total_writes = 0;
    pthread_mutex_init(&ctx->mutex, NULL);
    sem_init(&ctx->rw_mutex, 0, 1);
}

static void rw_destroy(RWContext* ctx) {
    pthread_mutex_destroy(&ctx->mutex);
    sem_destroy(&ctx->rw_mutex);
}

static void* reader_thread(void* arg) {
    ReaderArgs* ra = (ReaderArgs*)arg;
    RWContext* ctx = ra->ctx;

    for (int i = 0; i < ra->read_count; i++) {
        pthread_mutex_lock(&ctx->mutex);
        ctx->reader_count++;
        if (ctx->reader_count == 1) {
            sem_wait(&ctx->rw_mutex);
        }
        pthread_mutex_unlock(&ctx->mutex);

        printf("  [Reader-%d] Reading data: %d (readers: %d)\n",
               ra->id, ctx->data, ctx->reader_count);
        ctx->total_reads++;
        usleep(rand() % 300000);

        pthread_mutex_lock(&ctx->mutex);
        ctx->reader_count--;
        printf("  [Reader-%d] Done reading (readers left: %d)\n",
               ra->id, ctx->reader_count);
        if (ctx->reader_count == 0) {
            sem_post(&ctx->rw_mutex);
        }
        pthread_mutex_unlock(&ctx->mutex);

        usleep(rand() % 200000);
    }

    printf("  [Reader-%d] All reads complete\n", ra->id);
    free(ra);
    return NULL;
}

static void* writer_thread(void* arg) {
    WriterArgs* wa = (WriterArgs*)arg;
    RWContext* ctx = wa->ctx;

    for (int i = 0; i < wa->write_count; i++) {
        sem_wait(&ctx->rw_mutex);

        int old_val = ctx->data;
        ctx->data = old_val + wa->id * 10 + i;
        ctx->total_writes++;
        printf("  [Writer-%d] Wrote data: %d -> %d\n", wa->id, old_val, ctx->data);
        usleep(rand() % 400000);

        sem_post(&ctx->rw_mutex);

        usleep(rand() % 300000);
    }

    printf("  [Writer-%d] All writes complete\n", wa->id);
    free(wa);
    return NULL;
}

static void run_reader_writer(int num_readers, int num_writers,
                               int reads_per_reader, int writes_per_writer) {
    printf("\n");
    print_line('=', 70);
    printf("  Reader-Writer Problem Simulation (Reader Priority)\n");
    print_line('=', 70);
    printf("  Readers: %d, each reads %d times\n", num_readers, reads_per_reader);
    printf("  Writers: %d, each writes %d times\n", num_writers, writes_per_writer);
    print_line('=', 70);

    RWContext ctx;
    rw_init(&ctx, 100);
    srand((unsigned)time(NULL));

    pthread_t* readers = (pthread_t*)malloc(num_readers * sizeof(pthread_t));
    pthread_t* writers = (pthread_t*)malloc(num_writers * sizeof(pthread_t));

    for (int i = 0; i < num_readers; i++) {
        ReaderArgs* ra = (ReaderArgs*)malloc(sizeof(ReaderArgs));
        ra->id = i + 1;
        ra->read_count = reads_per_reader;
        ra->ctx = &ctx;
        pthread_create(&readers[i], NULL, reader_thread, ra);
    }

    for (int i = 0; i < num_writers; i++) {
        WriterArgs* wa = (WriterArgs*)malloc(sizeof(WriterArgs));
        wa->id = i + 1;
        wa->write_count = writes_per_writer;
        wa->ctx = &ctx;
        pthread_create(&writers[i], NULL, writer_thread, wa);
    }

    for (int i = 0; i < num_readers; i++) pthread_join(readers[i], NULL);
    for (int i = 0; i < num_writers; i++) pthread_join(writers[i], NULL);

    printf("\n");
    print_line('=', 70);
    printf("  Reader-Writer Simulation Complete\n");
    print_line('=', 70);
    printf("  Final data value: %d\n", ctx.data);
    printf("  Total reads: %d\n", ctx.total_reads);
    printf("  Total writes: %d\n", ctx.total_writes);
    print_line('=', 70);

    rw_destroy(&ctx);
    free(readers);
    free(writers);
}

int main(void) {
    printf("\n");
    print_line('=', 60);
    printf("  Reader-Writer Problem\n");
    print_line('=', 60);
    printf("\n  Select mode:\n");
    printf("  1. Quick demo (3 readers x3, 2 writers x2)\n");
    printf("  2. Custom parameters\n");
    printf("  0. Exit\n");
    print_line('=', 60);

    int mode = safe_input_int("Select: ");

    if (mode == -1 || mode == 1) {
        run_reader_writer(3, 2, 3, 2);
    } else if (mode == 2) {
        int nr = safe_input_int("Number of readers: ");
        int nw = safe_input_int("Number of writers: ");
        int rc = safe_input_int("Reads per reader: ");
        int wc = safe_input_int("Writes per writer: ");
        if (nr == -1 || nw == -1 || rc == -1 || wc == -1) {
            run_reader_writer(3, 2, 3, 2);
        } else {
            run_reader_writer(nr, nw, rc, wc);
        }
    }

    return 0;
}
