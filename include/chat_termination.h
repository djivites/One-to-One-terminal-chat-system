#ifndef CHAT_TERMINATION_H
#define CHAT_TERMINATION_H

#include <signal.h>

extern volatile sig_atomic_t keep_running;  // Declare the external variable

void handle_sigint(int sig);  // Declare the external function
int detect_peer_exit(int nbytes);
void terminate_chat(int fd_read, int fd_write, const char *fifo_path);

#endif

