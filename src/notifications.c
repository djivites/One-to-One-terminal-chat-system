#include <stdio.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>   // for system()
#include "notifications.h"

static int notify_enabled = 0;

// Enable notifications 
void enable_notifications() {
    notify_enabled = 1;
}

//Disable notifications 
void disable_notifications() {
    notify_enabled = 0;
}

// Check if notifications are enabled 
int notifications_enabled() {
    return notify_enabled;
}

// Produce a terminal beep using a system() call 
void beep_alert() {
    
    int ret = system("tput bel");

    if (ret != 0) {
        system("echo -ne '\\a'");
    }
}

// Signal handler for incoming alerts 
static void notification_handler(int sig) {
    (void)sig;
    if (notify_enabled) {
        beep_alert();  // Play beep when alert signal received
        fflush(stdout);
    }
}

// Set up the SIGUSR1 handler for notifications 
void setup_signal_handler() {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = notification_handler;
    sigaction(SIGUSR1, &sa, NULL);
}

// Send SIGUSR1 to another process to alert them 
void send_alert(pid_t pid) {
    if (pid > 0) {
        kill(pid, SIGUSR1);
    }
}

