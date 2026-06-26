#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <fcntl.h>

#define SHM_SIZE 1024
#define SEM_DATA_READY "/sem_data_ready_csc308"
#define SEM_DATA_DONE  "/sem_data_done_csc308"

int main(void) {
    sem_unlink(SEM_DATA_READY);
    sem_unlink(SEM_DATA_DONE);

    key_t key = ftok("shared_memory_ipc.c", 65);
    if (key == -1) {
        perror("ftok failed");
        exit(1);
    }

    int shmid = shmget(key, SHM_SIZE, IPC_CREAT | 0666);
    if (shmid < 0) {
        perror("shmget failed");
        exit(1);
    }

    sem_t *data_ready = sem_open(SEM_DATA_READY, O_CREAT, 0666, 0);
    sem_t *data_done  = sem_open(SEM_DATA_DONE,  O_CREAT, 0666, 0);
    if (data_ready == SEM_FAILED || data_done == SEM_FAILED) {
        perror("sem_open failed");
        exit(1);
    }

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork failed");
        exit(1);
    }

    if (pid == 0) {
        char *shared = (char *) shmat(shmid, NULL, 0);
        if (shared == (char *) -1) {
            perror("child shmat failed");
            exit(1);
        }

        const char *message = "Hello from the CHILD process via shared memory!";
        strcpy(shared, message);
        printf("[Child]  Wrote to shared memory: \"%s\"\n", shared);

        sem_post(data_ready);
        sem_wait(data_done);

        shmdt(shared);
        exit(0);
    } else {
        sem_wait(data_ready);

        char *shared = (char *) shmat(shmid, NULL, 0);
        if (shared == (char *) -1) {
            perror("parent shmat failed");
            exit(1);
        }

        printf("[Parent] Read from shared memory:  \"%s\"\n", shared);

        sem_post(data_done);

        shmdt(shared);
        wait(NULL);

        shmctl(shmid, IPC_RMID, NULL);
        sem_close(data_ready);
        sem_close(data_done);
        sem_unlink(SEM_DATA_READY);
        sem_unlink(SEM_DATA_DONE);

        printf("[Parent] Shared memory segment removed. Done.\n");
    }

    return 0;
}
