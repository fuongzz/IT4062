#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define MAX_CLIENTS 100

int clients[MAX_CLIENTS];
int number_of_clients = 0;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

void *handle_client(void *arg);

int main(){
    int listener_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = INADDR_ANY;
    bind(listener_socket, (struct sockaddr *)&server_addr, sizeof(server_addr));
    listen(listener_socket, 5);
    printf("Chatroom server is listening on port 8080...\n");
    while (1){
        int client_socket = accept(listener_socket, NULL, NULL);

        pthread_mutex_lock(&lock);
        if (number_of_clients >= MAX_CLIENTS){
            pthread_mutex_unlock(&lock);
            close(client_socket);
            continue;
        }
        clients[number_of_clients++] = client_socket;
        pthread_mutex_unlock(&lock);
        printf("Client %d connected. Clients now: %d\n", client_socket, number_of_clients);
        
        int *arg = malloc(sizeof(int));
        *arg = client_socket;
        pthread_t thread_id;
        pthread_create(&thread_id, NULL, handle_client, arg);
        pthread_detach(thread_id);
    }
    return 0;
}

void *handle_client(void *arg){
    int client_socket = *(int *)arg;
    free(arg);
    char buffer[1024];
    char message[1100];
    while (1){
        memset(buffer, 0, sizeof(buffer));
        int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
        if (bytes_received <= 0){
            break;
        }
        snprintf(message, sizeof(message), "Client %d: %s", client_socket, buffer);
        printf("%s", message);

        pthread_mutex_lock(&lock);
        for (int i = 0; i < number_of_clients; i++){
            if (clients[i] != client_socket)
                send(clients[i], message, strlen(message), 0);
        }
        pthread_mutex_unlock(&lock);
    }

    pthread_mutex_lock(&lock);
    for (int i = 0; i < number_of_clients; i++){
        if (clients[i] == client_socket){
            clients[i] = clients[number_of_clients - 1];
            number_of_clients--;
            break;
        }
    }
    pthread_mutex_unlock(&lock);

    printf("Client %d disconnected. Clients left: %d\n", client_socket, number_of_clients);
    close(client_socket);
    return NULL;
}
