#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>      // For open()
#include <unistd.h>     // For write(), close()
#include <sys/stat.h>   // For file permissions
#include "chat_logging.h"

// Open log file for chat history using system call
FILE *open_log_file(const char *username, const char *friend) {
    char log_path[256];
    snprintf(log_path, sizeof(log_path), "logs/chat_%s_%s.log", username, friend);
    
    // Use open() system call instead of fopen()
    int fd = open(log_path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) {
        perror("[ERROR] Could not open log file");
        return NULL;
    }
    
    // Convert file descriptor to FILE* for compatibility with existing code
    FILE *log_fp = fdopen(fd, "a");
    if (!log_fp) {
        perror("[ERROR] Could not convert fd to FILE*");
        close(fd);
        return NULL;
    }
    
    return log_fp;
}

// Close log file after reading or writing
void close_log_file(FILE *log_fp) {
    if (log_fp) {
        // fclose() internally calls close() system call
        fclose(log_fp);
    }
}

// Log chat messages to the file using write() system call
void log_message(FILE *log_fp, const char *user, const char *message) {
    if (log_fp == NULL) return;
    
    // Get timestamp
    time_t now = time(NULL);  // time() is a system call
    struct tm *tm_info = localtime(&now);
    char timestamp[20];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", tm_info);
    
    // Format the log entry
    char log_entry[2048];
    int len = snprintf(log_entry, sizeof(log_entry), "[%s] %s: %s\n", 
                       timestamp, user, message);
    
    // Get file descriptor from FILE*
    int fd = fileno(log_fp);
    
    // Use write() system call to write to file
    if (write(fd, log_entry, len) < 0) {
        perror("[ERROR] Failed to write log message");
    }
    
    // Use fsync() system call to flush to disk
    fsync(fd);
}

// Log file transfer (send or receive) using write() system call
void log_file_transfer(FILE *log_fp, const char *action, const char *filename, size_t filesize) {
    if (log_fp == NULL) return;
    
    // Get timestamp
    time_t now = time(NULL);  // time() is a system call
    struct tm *tm_info = localtime(&now);
    char timestamp[20];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", tm_info);
    
    // Format the log entry
    char log_entry[2048];
    int len = snprintf(log_entry, sizeof(log_entry), 
                       "[%s] [FILE %s] %s (%zu bytes)\n",
                       timestamp, action, filename, filesize);
    
    // Get file descriptor from FILE*
    int fd = fileno(log_fp);
    
    // Use write() system call to write to file
    if (write(fd, log_entry, len) < 0) {
        perror("[ERROR] Failed to write file transfer log");
    }
    
    // Use fsync() system call to flush to disk
    fsync(fd);
}
