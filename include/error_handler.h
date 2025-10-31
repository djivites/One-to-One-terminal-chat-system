#ifndef ERROR_HANDLER_H
#define ERROR_HANDLER_H

#include <errno.h>


// Logs error and exits program
void handle_fatal_error(const char *msg);

// Logs error but does not exit
void handle_nonfatal_error(const char *msg);

// Logs context-specific errors (e.g., login failed, friend not online)
void handle_context_error(const char *context, const char *detail);

#endif

