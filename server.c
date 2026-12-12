#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>


int main(){

    // we will follow this pipeline for server.c
    // socket -> bind -> listen -> accept -> recv and send -> close

    int server_fd , client_fd;

    struct sockaddr_in server_addr;
    char buffer[1024];

    server_fd = socket(AF_INET , SOCK_STREAM , 0);

    if(server_fd < 0) {
        perror("Socket creation failed");
        return 1;
    }

    // server configuration
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8090);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    //bind the socket to the port
    if(
        bind(server_fd , (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0
    ){
        perror("Bind failed");
        close(server_fd);
        return 1;
    }

    if(listen(server_fd , 5) < 0){
        perror("Listen failed");
        close(server_fd);
        return 1;
    }

    printf("server listening on port 8080...\n");


    //client connections
    client_fd = accept(server_fd , NULL , NULL);
    if(client_fd < 0){
        perror("Accept failed");
        close(server_fd);
        return 1;
    }

    printf("Client connected!\n");

    ssize_t bytes_received = recv(client_fd , buffer , sizeof(buffer) - 1 , 0);

    if(bytes_received > 0){
        
        buffer[bytes_received] = '\0';
        printf("Client says: %s\n", buffer);

        const char *response = "Hello from the server";
        send(client_fd , response , strlen(response) , 0);
    }

    close(client_fd);
    close(server_fd);

    return 0;
}


