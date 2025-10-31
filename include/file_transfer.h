#ifndef FILE_TRANSFER_H
#define FILE_TRANSFER_H

#include <stdio.h>

// Validate file before sending 
int validate_file_for_send(const char *filename);

// Send a file through FIFO 
int send_file(const char *filename, const char *fifo_path, FILE *log_fp);

// Receive a file through FIFO 
int receive_file(const char *save_as, const char *fifo_path, FILE *log_fp);

#endif
