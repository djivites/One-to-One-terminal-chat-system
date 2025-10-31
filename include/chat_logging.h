#ifndef CHAT_LOGGING_H
#define CHAT_LOGGING_H

#include <stdio.h>
#include <stdlib.h>

// Function to open a log file for chat history
FILE *open_log_file(const char *username, const char *friend);

// Function to close the log file
void close_log_file(FILE *log_fp);

// Function to log chat messages
void log_message(FILE *log_fp, const char *user, const char *message);

// Function to log file transfers (send or receive)
void log_file_transfer(FILE *log_fp, const char *action, const char *filename, size_t filesize);

#endif  

