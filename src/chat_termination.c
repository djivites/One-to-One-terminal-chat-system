
#include "chat_termination.h"
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include "fifo_utils.h"

// Externally declared variables from main.c
extern volatile sig_atomic_t keep_running;
extern int sig_pipe[2];
extern pid_t friend_pid;

// Detect if peer has exited (read returns 0 = EOF) 
int detect_peer_exit(int nbytes) {
    if (nbytes == 0) {
        keep_running = 0;
        // Wake up select() immediately
        write(sig_pipe[1], "x", 1);
        return 1;
    }
    return 0;
}


void terminate_chat(int fd_read, int fd_write, const char *fifo_path) {
    // Close write FD first (signals EOF to peer)
    if (fd_write >= 0) {
        close(fd_write);
    }
    
    // Close read FD
    if (fd_read >= 0) {
        close(fd_read);
    }
    
    // Remove FIFO
    if (fifo_path) {
        remove_fifo(fifo_path);
    }
    
    // Notify friend process via signal if PID exists
    if (friend_pid > 0) {
        kill(friend_pid, SIGINT);
    }
    
    // Print termination message
    printf("\r\033[K[INFO] Chat session terminated safely.\n");
    fflush(stdout);
}
