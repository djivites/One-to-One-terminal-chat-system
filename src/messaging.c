#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include "messaging.h"

// Send a message through FIFO
int send_message(int fd, const char *msg) {
    ssize_t n = write(fd, msg, strlen(msg));
    if (n < 0) {
        perror("[ERROR] write failed");
        return -1;  // return error
    }
    return (int)n;  // return number of bytes written
}

// Receive a message from FIFO
int receive_message(int fd, char *buf, size_t buf_size) {
    ssize_t n = read(fd, buf, buf_size - 1);
    if (n < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return 0; // no data available yet
        }
        perror("[ERROR] read failed");
        return -1; // error
    }
    if (n == 0) {
        return 0; // end of FIFO (no writer)
    }

    buf[n] = '\0';
    return (int)n; // return number of bytes read
}

