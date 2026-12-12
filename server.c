#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "net.h"

#define PORT 8090
#define MAX_FILE_SIZE (10 * 1024 * 1024)

int main(){

    // we will follow this pipeline for server.c
    // socket -> bind -> listen -> accept -> recv and send -> close

    int server_fd , client_fd;

    struct sockaddr_in server_addr;

    server_fd = socket(AF_INET , SOCK_STREAM , 0);

    if(server_fd < 0) {
        perror("Socket creation failed");
        return 1;
    }

    // re-use the port even if a socket previously used it
    int opt = 1;
    setsockopt(server_fd , SOL_SOCKET , SO_REUSEADDR , &opt , sizeof(opt));


    // server configuration
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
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

    printf("server listening on port %d...\n", PORT);

    //client connections
    client_fd = accept(server_fd , NULL , NULL);
    if(client_fd < 0){
        perror("client accept failed");
        close(server_fd);
        return 1;
    }

    printf("Client connected!\n");

    uint32_t network_size; // 4B file size header

    if(recv_all(client_fd , &network_size , sizeof(network_size)) < 0){
        perror("failed to receive file size\n");
        goto cleanup;
    }

    uint32_t file_size = ntohl(network_size);
    printf("incoming file size - %u bytes\n", file_size);

    // validate the size
    if(file_size == 0 || file_size > MAX_FILE_SIZE){
        printf("file size is too long\n");
        goto cleanup;
    }

    // allocate memory for incoming file
    unsigned char *buffer = malloc(file_size);
    if (buffer == NULL){
        perror("memory allocation error");
        goto cleanup;
    }


    if(recv_all(client_fd, buffer, file_size) < 0){
        perror("file transfer incomplete");
        free(buffer);
        goto cleanup;
    }


    printf("file received...\n");
    //save the file
    FILE *output = fopen("received_file_from_client.bin" , "wb");

    if(output == NULL){
        perror("fopen error");
        free(buffer);
        goto cleanup;
    }

    size_t write_to_file = fwrite(buffer , 1 , file_size , output);

    fclose(output);
    free(buffer);

    if(write_to_file != file_size){
        printf("failed to write full file\n");
        goto cleanup;
    }

    printf("file saved...\n");



    cleanup:
        close(client_fd);
        close(server_fd);

    return 0;
}


