#ifndef MESSAGING_H
#define MESSAGING_H
#include <stddef.h>  
int send_message(int fd, const char *msg);
int receive_message(int fd, char *buf, size_t buf_size);

#endif

