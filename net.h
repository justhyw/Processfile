#ifndef NET_H
#define NET_H

#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 8892
#define SIZE 512

int listen_local(void);
int connect_local(void);
void serve(int fd);
void handle(int fd, char *request);

#endif
