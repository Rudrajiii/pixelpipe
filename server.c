#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "net.h"
#include "image.h"

#define PORT 8090
#define MAX_FILE_SIZE (10 * 1024 * 1024)

int main(){

    // we will follow this pipeline for server.c
    // socket -> bind -> listen -> accept -> recv and send -> close
    int status;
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
        status = 1;
        goto cleanup;
    }

    uint32_t file_size = ntohl(network_size);
    printf("incoming file size - %u bytes\n", file_size);

    // validate the size
    if(file_size == 0 || file_size > MAX_FILE_SIZE){
        printf("file size is too long\n");
        status = 1;
        goto cleanup;
    }

    // allocate memory for incoming file
    unsigned char *buffer = malloc(file_size);
    if (buffer == NULL){
        perror("memory allocation error\n");
        status = 1;
        goto cleanup;
    }


    if(recv_all(client_fd, buffer, file_size) < 0){
        perror("file transfer incomplete\n");
        free(buffer);
        status = 1;
        goto cleanup;
    }


    unsigned char *encoded_data_of_processed_image = NULL;
    size_t processed_image_size = 0;

    int res = convert_to_grayscale(
        buffer,
        (size_t)file_size,
        &encoded_data_of_processed_image,
        &processed_image_size
    );

    free(buffer);


    if(res != 0){
        printf("image processing failed...\n");
        status = 1;
        goto cleanup;
    }

    // checking response size fits our 4byte protocol header...
    if(processed_image_size == 0 || processed_image_size > UINT32_MAX){
        printf("invalid processed image size...\n");
        free(encoded_data_of_processed_image);
        status = 1;
        goto cleanup;
    }


    // convert back to network bytes
    uint32_t response_size = htonl((uint32_t)processed_image_size);


    // 1. send processed image size
    // 2. send processed image bytes

    if(send_all(client_fd , &response_size , sizeof(response_size)) < 0){
        printf("failed to send response header...\n");
        free(encoded_data_of_processed_image);
        status = 1;
        goto cleanup;
    }

    if(send_all(client_fd , encoded_data_of_processed_image , processed_image_size) < 0){
        printf("invalid processed image bytes...\n");
        free(encoded_data_of_processed_image);
        status = 1;
        goto cleanup;
    }

    

    // // save the returned the png buffer
    // FILE *output = fopen("output/grayscale_prod_img.jpg" , "wb");

    // if(output == NULL){
    //     perror("failed to create output image...");
    //     free(encoded_data_of_processed_image);
    //     status = 1;
    //     goto cleanup;
    // }

    // size_t bytes_written = fwrite(
    //     encoded_data_of_processed_image , 1 , processed_image_size , output
    // );

    // fclose(output);
    // free(encoded_data_of_processed_image);

    // if (bytes_written != processed_image_size){
    //     printf("failed to write complete output image...\n");
    //     status = 1;
    //     goto cleanup;
    // }

    // printf("processed and saved client's file...\n");


    printf("processed image sent to client (%zu bytes)...\n" , processed_image_size);
    free(encoded_data_of_processed_image);

    status = 0;
    cleanup:
        close(client_fd);
        close(server_fd);

    return status;
}


