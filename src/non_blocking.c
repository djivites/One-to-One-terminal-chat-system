#include "messaging.h"
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/select.h>
#include <errno.h>
#include <stdlib.h>
#include <signal.h>
#include "non_blocking.h"

#define BUFFER_SIZE 1024

// External variables from main.c
extern volatile sig_atomic_t keep_running;
extern int sig_pipe[2];

void non_blocking_chat(ChatContext *ctx, 
                       void (*user_input_callback)(ChatContext*, char*),
                       void (*incoming_data_callback)(ChatContext*, char*, int)) {
    char buffer[BUFFER_SIZE];
    
    while (keep_running) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(STDIN_FILENO, &fds);
        FD_SET(ctx->fd_read, &fds);
        FD_SET(sig_pipe[0], &fds);
        
        int max_fd = ctx->fd_read;
        if (STDIN_FILENO > max_fd) max_fd = STDIN_FILENO;
        if (sig_pipe[0] > max_fd) max_fd = sig_pipe[0];
        
        // Use select() system call for non-blocking I/O multiplexing
        int activity = select(max_fd + 1, &fds, NULL, NULL, NULL);
        
        if (activity < 0 && errno != EINTR) {
            break;
        }
        
        // Handle signal pipe wake-up
        if (FD_ISSET(sig_pipe[0], &fds)) {
            char d[10];
            read(sig_pipe[0], d, sizeof(d));
            break;
        }
        
        // Handle incoming message from friend
        if (FD_ISSET(ctx->fd_read, &fds)) {
            int n = receive_message(ctx->fd_read, buffer, sizeof(buffer));
            if (n > 0 && incoming_data_callback) {
                incoming_data_callback(ctx, buffer, n);
            }
        }
        
        // Handle user input
        if (FD_ISSET(STDIN_FILENO, &fds)) {
            if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
                if (user_input_callback) {
                    user_input_callback(ctx, buffer);
                }
            }
        }
    }
}
