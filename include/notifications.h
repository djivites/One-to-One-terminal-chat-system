#ifndef NOTIFICATIONS_H
#define NOTIFICATIONS_H

#include <sys/types.h>

// Notification control 
void enable_notifications(void);
void disable_notifications(void);
int notifications_enabled(void);

// Signal handling 
void setup_signal_handler(void);
void send_alert(pid_t pid);

// Beep function 
void beep_alert(void);

#endif

