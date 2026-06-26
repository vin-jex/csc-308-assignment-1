#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define BUFFER_SIZE 5
#define NUM_ITEMS 10

int buffer[BUFFER_SIZE];
int in = 0, out = 0;

sem_t mutex_sem;
sem_t empty_sem;
sem_t full_sem;

void *producer(void *arg) {
    for (int i = 1; i <= NUM_ITEMS; i++) {
        sem_wait(&empty_sem);
        sem_wait(&mutex_sem);

        buffer[in] = i;
        printf("[Producer] produced item %-3d -> slot %d   (buffer fills up)\n", i, in);
        in = (in + 1) % BUFFER_SIZE;

        sem_post(&mutex_sem);
        sem_post(&full_sem);

        usleep(300000);
    }
    return NULL;
}

void *consumer(void *arg) {
    for (int i = 1; i <= NUM_ITEMS; i++) {
        sem_wait(&full_sem);
        sem_wait(&mutex_sem);

        int item = buffer[out];
        printf("[Consumer] consumed item %-3d <- slot %d   (buffer drains)\n", item, out);
        out = (out + 1) % BUFFER_SIZE;

        sem_post(&mutex_sem);
        sem_post(&empty_sem);

        sleep(1);
    }
    return NULL;
}

int main(void) {
    pthread_t prod_thread, cons_thread;

    printf("=== Producer-Consumer Simulation ===\n");
    printf("Buffer size: %d, Items to produce/consume: %d\n", BUFFER_SIZE, NUM_ITEMS);
    printf("(Producer is faster than consumer, so watch the buffer fill up.)\n\n");

    sem_init(&mutex_sem, 0, 1);
    sem_init(&empty_sem, 0, BUFFER_SIZE);
    sem_init(&full_sem, 0, 0);

    pthread_create(&prod_thread, NULL, producer, NULL);
    pthread_create(&cons_thread, NULL, consumer, NULL);

    pthread_join(prod_thread, NULL);
    pthread_join(cons_thread, NULL);

    sem_destroy(&mutex_sem);
    sem_destroy(&empty_sem);
    sem_destroy(&full_sem);

    printf("\nDone. All %d items produced and consumed with no overflow or deadlock.\n", NUM_ITEMS);
    return 0;
}
