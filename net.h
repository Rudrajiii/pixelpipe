#ifndef NET_H
#define NET_H

#include <stddef.h>

int send_all(int sock_fd , const void *buffer , size_t length);
int recv_all(int sock_fd , void *buffer , size_t length);

#endif

