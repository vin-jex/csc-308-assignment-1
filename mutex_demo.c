#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#define NUM_THREADS 10
#define INCREMENTS_PER_THREAD 5000000

long shared_counter = 0;
int use_mutex = 1;
pthread_mutex_t lock;

void *increment_counter(void *arg) {
    for (int i = 0; i < INCREMENTS_PER_THREAD; i++) {
        if (use_mutex) {
            pthread_mutex_lock(&lock);
            shared_counter++;
            pthread_mutex_unlock(&lock);
        } else {
            shared_counter++;
        }
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    pthread_t threads[NUM_THREADS];
    long expected = (long)NUM_THREADS * INCREMENTS_PER_THREAD;

    if (argc > 1 && strcmp(argv[1], "nomutex") == 0) {
        use_mutex = 0;
    }

    printf("=== Mutex Lock Demonstration ===\n");
    printf("Mode: %s\n", use_mutex ? "WITH mutex" : "WITHOUT mutex");
    printf("Threads: %d, Increments per thread: %d\n", NUM_THREADS, INCREMENTS_PER_THREAD);
    printf("Expected final counter: %ld\n\n", expected);

    if (use_mutex) {
        pthread_mutex_init(&lock, NULL);
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_create(&threads[i], NULL, increment_counter, NULL);
    }
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    if (use_mutex) {
        pthread_mutex_destroy(&lock);
    }

    printf("Actual final counter:  %ld\n", shared_counter);

    if (shared_counter == expected) {
        printf("Result: CORRECT (matches expected value)\n");
    } else {
        printf("Result: INCORRECT - lost updates due to race condition (%ld missing)\n",
               expected - shared_counter);
    }

    return 0;
}
