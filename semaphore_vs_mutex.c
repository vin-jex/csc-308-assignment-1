#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

#define NUM_THREADS 8
#define INCREMENTS_PER_THREAD 200000

long counter_mutex = 0;
long counter_sem = 0;

pthread_mutex_t lock;
sem_t binary_sem;
sem_t counting_sem;

static double elapsed_seconds(struct timespec start, struct timespec end) {
    return (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
}

void *increment_with_mutex(void *arg) {
    for (int i = 0; i < INCREMENTS_PER_THREAD; i++) {
        pthread_mutex_lock(&lock);
        counter_mutex++;
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

void *increment_with_semaphore(void *arg) {
    for (int i = 0; i < INCREMENTS_PER_THREAD; i++) {
        sem_wait(&binary_sem);
        counter_sem++;
        sem_post(&binary_sem);
    }
    return NULL;
}

void *counting_semaphore_worker(void *arg) {
    long id = (long)arg;

    sem_wait(&counting_sem);
    printf("[Thread %ld] entered critical section (slot acquired)\n", id);
    sleep(2);
    printf("[Thread %ld] leaving critical section\n", id);
    sem_post(&counting_sem);

    return NULL;
}

void run_mutex_vs_semaphore_comparison(void) {
    pthread_t threads[NUM_THREADS];
    struct timespec start, end;
    long expected = (long)NUM_THREADS * INCREMENTS_PER_THREAD;

    printf("=== Part A & B: Mutex vs Binary Semaphore ===\n");
    printf("Threads: %d, Increments per thread: %d\n", NUM_THREADS, INCREMENTS_PER_THREAD);
    printf("Expected final value (each): %ld\n\n", expected);

    /* Mutex timing */
    pthread_mutex_init(&lock, NULL);
    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, increment_with_mutex, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);
    clock_gettime(CLOCK_MONOTONIC, &end);
    pthread_mutex_destroy(&lock);

    printf("[Mutex]     final counter = %-10ld time = %.4f s\n",
           counter_mutex, elapsed_seconds(start, end));

    /* Semaphore timing */
    sem_init(&binary_sem, 0, 1);
    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, increment_with_semaphore, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);
    clock_gettime(CLOCK_MONOTONIC, &end);
    sem_destroy(&binary_sem);

    printf("[Semaphore] final counter = %-10ld time = %.4f s\n",
           counter_sem, elapsed_seconds(start, end));

    printf("\nBoth approaches give the CORRECT final value. Mutexes are usually\n");
    printf("a little cheaper for plain binary exclusion since they are a lighter,\n");
    printf("thread-only primitive; semaphores carry more general bookkeeping but\n");
    printf("can also be used between unrelated processes and support counting.\n");
}

void run_counting_semaphore_demo(void) {
    pthread_t threads[6];

    printf("=== Part C: Counting Semaphore (capacity = 3) ===\n");
    printf("6 threads will try to enter, but only 3 may be inside at once.\n\n");

    sem_init(&counting_sem, 0, 3);

    for (long i = 0; i < 6; i++) {
        pthread_create(&threads[i], NULL, counting_semaphore_worker, (void *)i);
    }
    for (int i = 0; i < 6; i++) {
        pthread_join(threads[i], NULL);
    }

    sem_destroy(&counting_sem);
}

int main(int argc, char *argv[]) {
    if (argc > 1 && strcmp(argv[1], "counting") == 0) {
        run_counting_semaphore_demo();
    } else {
        run_mutex_vs_semaphore_comparison();
    }
    return 0;
}
