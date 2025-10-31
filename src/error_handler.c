#include "error_handler.h"
#include <unistd.h>     // write, _exit
#include <stdlib.h>     // EXIT_FAILURE
#include <string.h>     // strerror
#include <stdio.h>      // snprintf
#include <errno.h>      // errno

// Fatal error: log and exit
void handle_fatal_error(const char *msg) {
    char buf[256];
    int len;

    if (errno != 0) {
        len = snprintf(buf, sizeof(buf), "[FATAL] %s: %s\n", msg, strerror(errno));
    } else {
        len = snprintf(buf, sizeof(buf), "[FATAL] %s\n", msg);
    }

    if (len > 0) write(STDERR_FILENO, buf, len);
    _exit(EXIT_FAILURE);
}

// Non-fatal error: log only
void handle_nonfatal_error(const char *msg) {
    char buf[256];
    int len;

    if (errno != 0) {
        len = snprintf(buf, sizeof(buf), "[WARNING] %s: %s\n", msg, strerror(errno));
    } else {
        len = snprintf(buf, sizeof(buf), "[WARNING] %s\n", msg);
    }

    if (len > 0) write(STDERR_FILENO, buf, len);
}

// Context-specific error (always takes custom detail, never errno)
void handle_context_error(const char *context, const char *detail) {
    char buf[256];
    int len = snprintf(buf, sizeof(buf), "[ERROR] %s: %s\n", context, detail);
    if (len > 0) write(STDERR_FILENO, buf, len);
}

