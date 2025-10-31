#include "scheduler.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>
#include <fcntl.h>   // needed for open()
#include <errno.h>
#include <time.h>    // for nanosleep

struct sched_args {
    char fifo_path[256];
    char message[512];
    unsigned int delay;
};

void* deliver_message(void* arg) {
    struct sched_args *sa = (struct sched_args*) arg;

  
    struct timespec ts;
    ts.tv_sec = sa->delay;
    ts.tv_nsec = 0;
    while (nanosleep(&ts, &ts) == -1 && errno == EINTR) {
        // Interrupted by signal, continue with remaining time
        continue;
    }

    int fd = open(sa->fifo_path, O_WRONLY | O_NONBLOCK);
    if (fd != -1) {
        write(fd, sa->message, strlen(sa->message));
        close(fd);
    }

  
    printf("\n[INFO] Scheduled message delivered.\nYou: ");
    fflush(stdout);

    free(sa);
    return NULL;
}

int schedule_message(const char *fifo_path, const char *message, unsigned int delay) {
    struct sched_args *sa = malloc(sizeof(struct sched_args));
    if (!sa) return -1;

    strncpy(sa->fifo_path, fifo_path, sizeof(sa->fifo_path)-1);
    sa->fifo_path[sizeof(sa->fifo_path)-1] = '\0';
    strncpy(sa->message, message, sizeof(sa->message)-1);
    sa->message[sizeof(sa->message)-1] = '\0';
    sa->delay = delay;

    pthread_t tid;
    if (pthread_create(&tid, NULL, deliver_message, sa) != 0) {
        free(sa);
        return -1;
    }
    pthread_detach(tid);


    printf("\n[INFO] Message scheduled.\n ");
    fflush(stdout);

    return 0;
}

