#include "net.h"

#include <sys/socket.h>
#include <sys/types.h>

int send_all(int sock_fd , const void *buffer , size_t length){

    // buffer -> socket
    const char *ptr = buffer;
    size_t total_sent = 0;

    while (total_sent < length){
        ssize_t sent = send(
            sock_fd,
            ptr + total_sent,
            length - total_sent,
            0
        );

        if(sent <= 0){
            return -1;
        }

        total_sent += sent;
    }

    return 0;

}

int recv_all(int sock_fd , void *buffer , size_t length){

    // socket -> buffer
    char *ptr = buffer;
    size_t total_received = 0;

    while (total_received < length){

        ssize_t received = recv(
            sock_fd,
            ptr + total_received,
            length - total_received,
            0
        );

        if(received <= 0){
            return -1;
        }

        total_received += received;
    }

    return 0;
}

