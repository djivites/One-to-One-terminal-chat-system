#include "file_transfer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#include <sys/select.h>
#include <sys/time.h>

#include "chat_logging.h"

#define BUFFER_SIZE 4096

// Send a file through FIFO
int send_file(const char *filename, const char *fifo_path, FILE *log_fp) {
    //  Check if file exists BEFORE attempting to send
    if (access(filename, F_OK) != 0) {
        fprintf(stderr, "[ERROR] File '%s' does not exist\n", filename);
        return -1;
    }
    
    int file_fd = open(filename, O_RDONLY);
    if (file_fd < 0) {
        perror("[ERROR] Cannot open file to send");
        return -1;
    }

    // Get file size
    struct stat st;
    if (fstat(file_fd, &st) < 0) {
        perror("[ERROR] Cannot get file size");
        close(file_fd);
        return -1;
    }
    off_t file_size = st.st_size;

    printf("[INFO] Preparing to send file '%s' (%ld bytes)\n", filename, (long)file_size);
    fflush(stdout);

    // Open in BLOCKING mode - will wait until receiver opens
    int fifo_fd = open(fifo_path, O_WRONLY);
    if (fifo_fd < 0) {
        perror("[ERROR] Cannot open FIFO for writing");
        close(file_fd);
        return -1;
    }

    // Send filename and file size header
    char header[256];
    int header_len = snprintf(header, sizeof(header), "FILENAME:%s\nSIZE:%ld\n", filename, (long)file_size);
    ssize_t written = write(fifo_fd, header, header_len);
    if (written != header_len) {
        perror("[ERROR] Failed to send file header");
        close(file_fd);
        close(fifo_fd);
        return -1;
    }

    // Log file transfer start
    log_file_transfer(log_fp, "SENT", filename, file_size);

    // Send file data
    char buffer[BUFFER_SIZE];
    ssize_t bytes_read;
    size_t total_sent = 0;

    while ((bytes_read = read(file_fd, buffer, BUFFER_SIZE)) > 0) {
        ssize_t total_written = 0;

        while (total_written < bytes_read) {
            ssize_t bytes_written = write(fifo_fd, buffer + total_written, bytes_read - total_written);
            if (bytes_written < 0) {
                perror("[ERROR] Error writing to FIFO");
                close(file_fd);
                close(fifo_fd);
                return -1;
            }
            total_written += bytes_written;
        }
        total_sent += bytes_read;
    }

    if (bytes_read < 0) {
        perror("[ERROR] Error reading file");
        close(file_fd);
        close(fifo_fd);
        return -1;
    }

    close(file_fd);
    close(fifo_fd);

    printf("[INFO] File '%s' sent successfully (%zu bytes).\n", filename, total_sent);
    return 0;
}

// Receive a file through FIFO
int receive_file(const char *save_as, const char *fifo_path, FILE *log_fp) {
    // Open FIFO for reading in BLOCKING mode
    int fifo_fd = open(fifo_path, O_RDONLY);
    if (fifo_fd < 0) {
        perror("[ERROR] Cannot open FIFO for reading");
        return -1;
    }

    char buffer[BUFFER_SIZE];
    ssize_t bytes;
    size_t total_bytes_received = 0;
    off_t expected_size = -1;
    int header_read = 0;
    char sender_filename[256] = {0};

    // Read header with filename and file size
    char header_buf[512];
    int header_idx = 0;
    int newline_count = 0;
  
    while (newline_count < 2 && header_idx < (int)sizeof(header_buf) - 1) {
        bytes = read(fifo_fd, &header_buf[header_idx], 1);
        if (bytes < 0) {
            perror("[ERROR] Failed to read header byte");
            close(fifo_fd);
            return -1;
        }
        if (bytes == 0) {
            fprintf(stderr, "[ERROR] Sender closed connection before sending header\n");
            close(fifo_fd);
            return -1;
        }
        if (header_buf[header_idx] == '\n') {
            newline_count++;
            if (newline_count == 2) {
                header_buf[header_idx] = '\0';
                break;
            }
        }
        header_idx++;
    }

    // Parse header
    char *line = header_buf;
    char *next_line;
    int line_count = 0;
    
    while (line_count < 2 && line < header_buf + header_idx) {
        next_line = strchr(line, '\n');
        if (next_line) {
            *next_line = '\0';
        }
        
        if (strncmp(line, "FILENAME:", 9) == 0) {
            strncpy(sender_filename, line + 9, sizeof(sender_filename) - 1);
            sender_filename[sizeof(sender_filename) - 1] = '\0';
        } else if (strncmp(line, "SIZE:", 5) == 0) {
            expected_size = atol(line + 5);
            header_read = 1;
        }
        
        if (!next_line) break;
        line = next_line + 1;
        line_count++;
    }

  
    if (!header_read || expected_size < 0) {
        fprintf(stderr, "[ERROR] Invalid or missing file size header\n");
        close(fifo_fd);
        return -1;
    }

   
    if (expected_size == 0) {
        FILE *fp = fopen(save_as, "wb");
        if (!fp) {
            perror("[ERROR] Cannot create empty output file");
            close(fifo_fd);
            return -1;
        }
        fclose(fp);
        close(fifo_fd);
        printf("[INFO] Empty file received successfully as '%s' (0 bytes).\n", save_as);
        return 0;
    }

    // Check if save_as filename matches sender's filename
    if (strlen(sender_filename) > 0 && strcmp(save_as, sender_filename) == 0) {
        fprintf(stderr, "[ERROR] You cannot save the file with the same name as the sender's file name '%s'\n", sender_filename);
        close(fifo_fd);
        return -1;
    }

    // Check if file already exists
    if (access(save_as, F_OK) == 0) {
        printf("[WARNING] File '%s' already exists. Overwrite? (y/n): ", save_as);
        char response = getchar();
        getchar(); // consume newline
        if (response != 'y' && response != 'Y') {
            printf("[INFO] File receive cancelled.\n");
            close(fifo_fd);
            return -1;
        }
    }

    FILE *fp = fopen(save_as, "wb");
    if (!fp) {
        perror("[ERROR] Cannot create output file");
        close(fifo_fd);
        return -1;
    }

    // Log file transfer start
    log_file_transfer(log_fp, "RECEIVED", save_as, expected_size);

    // Read file data
    while (total_bytes_received < (size_t)expected_size) {
        size_t to_read = BUFFER_SIZE;
        if (expected_size - total_bytes_received < (off_t)BUFFER_SIZE) {
            to_read = expected_size - total_bytes_received;
        }

        bytes = read(fifo_fd, buffer, to_read);
        
        if (bytes < 0) {
            perror("[ERROR] Reading from FIFO failed");
            break;
        }
        
        if (bytes == 0) {
            fprintf(stderr, "[WARNING] Sender closed connection early\n");
            break;
        }

        if (fwrite(buffer, 1, bytes, fp) != (size_t)bytes) {
            perror("[ERROR] Failed to write to output file");
            break;
        }
        
        total_bytes_received += bytes;
    }

    fclose(fp);
    close(fifo_fd);

    if (total_bytes_received == 0) {
        fprintf(stderr, "[ERROR] No data received! The file '%s' may be incomplete or empty.\n", save_as);
        return -1;
    }

    if (total_bytes_received != (size_t)expected_size) {
        printf("[WARNING] Expected %ld bytes but received %zu bytes\n", 
               (long)expected_size, total_bytes_received);
    } else {
        printf("[INFO] File received successfully as '%s' (%zu bytes).\n", 
               save_as, total_bytes_received);
    }

    return 0;
}

