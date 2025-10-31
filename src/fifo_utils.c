#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>  
#include "fifo_utils.h"

int create_fifo(const char *fifo_name) {
    if (access(fifo_name, F_OK) == 0) {
        printf("[INFO] FIFO already exists: %s\n", fifo_name);
        return 0;
    }
    if (mkfifo(fifo_name, 0666) != 0) {
        perror("mkfifo");
        return -1;
    }
    return 0;
}

int remove_fifo(const char *fifo_name) {
    if (unlink(fifo_name) != 0) {
        if (errno != ENOENT) {
            perror("unlink");
            return -1;
        }
    }
    return 0;
}

