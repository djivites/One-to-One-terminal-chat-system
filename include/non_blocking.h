
#ifndef NON_BLOCKING_H
#define NON_BLOCKING_H

#include <stdio.h>

// Chat context structure 
typedef struct {
    int fd_read;
    int fd_write;
    const char *username;
    const char *friend;
    const char *friend_fifo_path;
    const char *friend_file_fifo_path;
    const char *file_fifo_path;
    FILE *log_fp;
} ChatContext;

void non_blocking_chat(ChatContext *ctx,
                       void (*user_input_callback)(ChatContext*, char*),
                       void (*incoming_data_callback)(ChatContext*, char*, int));

#endif 
