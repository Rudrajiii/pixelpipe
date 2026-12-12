#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "net.h"

#define PORT 8090
#define MAX_FILE_SIZE (10 * 1024 * 1024)

int main(int argc , char *argv[]){

    //we will follow this pipeline in client.c
    // socket -> accept -> send and recv -> close

    if (argc != 2){
        printf("usage %s <file_path>\n" , argv[0]);
        return 1;
    }

    FILE *input = fopen(argv[1] , "rb");

    if(input == NULL){
        perror("input error");
        return 1;
    }


    if(fseek(input , 0 , SEEK_END) != 0){
        fclose(input);
        return 1;
    }

    long file_size = ftell(input);

    if(file_size <= 0 || file_size > MAX_FILE_SIZE){
        printf("file size is too long\n");
        fclose(input);
        return 1;
    }


    rewind(input);


    // allocate memory and read the file
    unsigned char *buffer = malloc(file_size);
    if(buffer == NULL){
        perror("memory allocation error");
        fclose(input);
        return 1;
    }

    size_t bytes_read = fread(buffer , 1 , file_size , input);
    fclose(input);

    if(file_size != (size_t)bytes_read){
        printf("could not read full file\n");
        free(buffer);
        return 1;
    }


    struct sockaddr_in server_addr;

    // tcp socket
    int sock_fd = socket(AF_INET , SOCK_STREAM , 0);

    if(sock_fd < 0){
        perror("socket creation failed");
        free(buffer);
        return 1;
    }


    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);

    // convert 127.0.0.0 to binary 
    inet_pton(AF_INET , "127.0.0.1" , &server_addr.sin_addr);
    
    //now connect to server
    if(connect(sock_fd ,
              (struct sockaddr*)&server_addr,
              sizeof(server_addr)) < 0){
                perror("connection failed");
                close(sock_fd);
                free(buffer);
                return 1;
    }

    printf("connected to server...\n");

    // send 4B size header to server
    uint32_t network_size = htonl((uint32_t)file_size);

    if (send_all(sock_fd , &network_size , sizeof(network_size)) < 0){
        printf("failed to send header\n");
        goto cleanup;
    }

    printf("sending %ldB...\n" , file_size);

    // send file contents
    if (send_all(sock_fd , buffer , file_size) < 0){
        printf("file transfer failed...\n");
        goto cleanup;
    }
    
    printf("file transfered...\n");

    cleanup:
        free(buffer);
        close(sock_fd);

    return 0;






}