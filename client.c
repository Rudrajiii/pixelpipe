#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

int main(){

    //we will follow this pipeline in client.c
    // socket -> accept -> send and recv -> close

    struct sockaddr_in server_addr;
    char buffer[1024] = {0};

    // tcp socket
    int sock_fd = socket(AF_INET , SOCK_STREAM , 0);

    if(sock_fd < 0){
        perror("socket creation failed");
        return 1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8090);

    // convert 127.0.0.0 to binary 
    inet_pton(AF_INET , "127.0.0.1" , &server_addr.sin_addr);
    
    //now connect to server
    if(connect(sock_fd ,
              (struct sockaddr*)&server_addr,
              sizeof(server_addr)) < 0){
                perror("connection failed");
                close(sock_fd);
                return 1;
    }

    printf("connected to server...\n");

    const char *message = "sending 10B from client...";
    // send to server
    send(sock_fd , message , strlen(message) , 0);
    // get data from server
    ssize_t bytes_received = recv(sock_fd , buffer , sizeof(buffer) - 1, 0);

    if(bytes_received > 0){
        buffer[bytes_received] = '\0';
        printf("server says: %s\n" , buffer);
    }

    close(sock_fd);

    return 0;






}