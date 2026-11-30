#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>

// Lưu lại danh sách các socket của client
// Từ danh sách client này, chúng ta có thể viết được
// chatroom server

void *handle_client(void *arg);

int main(){
    int listener_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = INADDR_ANY;
    bind(listener_socket, (struct sockaddr *)&server_addr, sizeof(server_addr));
    listen(listener_socket, 5);
    printf("Server is listening on port 8080...\n");
    while (1){
        int client_socket = accept(listener_socket, NULL, NULL);
        pthread_t thread_id;
        pthread_create(&thread_id, NULL, handle_client, (void *)&client_socket);
        pthread_detach(thread_id);
    }
    return 0;
}

void *handle_client(void *arg){
    int client_socket = *(int *)arg;
    char buffer[1024];
    while (0 == 0){
        memset(buffer, 0, sizeof(buffer));
        int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
        if (bytes_received <= 0){
            printf("Connection error or client disconnected.\n");
            break;
        }
        printf("Received: %s\n", buffer);
        send(client_socket, buffer, bytes_received, 0);
    }
    close(client_socket);   
    return NULL;    
}

