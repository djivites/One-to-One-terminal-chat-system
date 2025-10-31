#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>    
#include <fcntl.h>     
#include <sys/stat.h>  // S_IRUSR, S_IWUSR
#include "auth.h"

#define CRED_FILE "credentials.txt"

// Check if a user exists
int user_exists(const char *username) {
    int fd = open(CRED_FILE, O_RDONLY);
    if (fd < 0) return 0;

    char buffer[256];
    ssize_t n;
    while ((n = read(fd, buffer, sizeof(buffer)-1)) > 0) {
        buffer[n] = '\0';
        char *line = strtok(buffer, "\n");
        while (line) {
            char user[128];
            sscanf(line, "%127[^:]", user);
            if (strcmp(user, username) == 0) {
                close(fd);
                return 1;
            }
            line = strtok(NULL, "\n");
        }
    }
    close(fd);
    return 0;
}

// Signup a new user
int signup_user(const char *username, const char *password) {
    int fd = open(CRED_FILE, O_WRONLY | O_CREAT | O_APPEND, S_IRUSR | S_IWUSR);
    if (fd < 0) return 0;

    char line[256];
    int len = snprintf(line, sizeof(line), "%s:%s\n", username, password);
    if (write(fd, line, len) != len) {
        close(fd);
        return 0;
    }
    close(fd);
    return 1;
}

// Login user
int login_user(const char *username, const char *password) {
    int fd = open(CRED_FILE, O_RDONLY);
    if (fd < 0) return 0;

    char buffer[256];
    ssize_t n;
    while ((n = read(fd, buffer, sizeof(buffer)-1)) > 0) {
        buffer[n] = '\0';
        char *line = strtok(buffer, "\n");
        while (line) {
            char user[128], pass[128];
            sscanf(line, "%127[^:]:%127s", user, pass);
            if (strcmp(user, username) == 0 && strcmp(pass, password) == 0) {
                close(fd);
                return 1;
            }
            line = strtok(NULL, "\n");
        }
    }
    close(fd);
    return 0;
}

