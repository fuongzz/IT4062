#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define MAX_CLIENTS 10

int main(){
    int listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == -1){
        perror("socket");
        return 1;
    }

    int opt = 1;
    if (setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1){
        perror("setsockopt");
        close(listener);
        return 1;
    }

    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = INADDR_ANY;
    if (bind(listener, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1 ||
        listen(listener, 5) == -1){
        perror("bind or listen");
        close(listener);
        return 1;
    }
    if (listener >= FD_SETSIZE){
        fprintf(stderr, "Listener exceeds FD_SETSIZE\n");
        close(listener);
        return 1;
    }

    int client_list[MAX_CLIENTS];
    for (int i = 0; i < MAX_CLIENTS; i++){
        client_list[i] = -1;
    }
    printf("Server is listening on port 8080\n");

    while (1){
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(listener, &read_fds);
        int max_fd = listener;
        for (int i = 0; i < MAX_CLIENTS; i++){
            if (client_list[i] != -1){
                FD_SET(client_list[i], &read_fds);
                if (client_list[i] > max_fd){
                    max_fd = client_list[i];
                }
            }
        }

        if (select(max_fd + 1, &read_fds, NULL, NULL, NULL) == -1){
            if (errno == EINTR) continue;
            perror("select");
            break;
        }

        if (FD_ISSET(listener, &read_fds)){
            int client = accept(listener, NULL, NULL);
            if (client == -1){
                perror("accept");
            } else {
                int i;
                for (i = 0; i < MAX_CLIENTS && client_list[i] != -1; i++);
                if (i == MAX_CLIENTS || client >= FD_SETSIZE){
                    printf("Cannot accept client %d\n", client);
                    close(client);
                } else {
                    client_list[i] = client;
                    printf("New client connected: %d\n", client);
                }
            }
        }

        for (int i = 0; i < MAX_CLIENTS; i++){
            int client = client_list[i];
            if (client == -1 || !FD_ISSET(client, &read_fds)) continue;

            char buffer[1024];
            ssize_t bytes_received = recv(client, buffer, sizeof(buffer), 0);
            if (bytes_received <= 0){
                if (bytes_received < 0 && errno == EINTR) continue;
                if (bytes_received < 0) perror("recv");
                printf("Client %d disconnected\n", client);
                close(client);
                client_list[i] = -1;
                continue;
            }

            printf("Received %zd bytes from client %d\n", bytes_received, client);
            for (int j = 0; j < MAX_CLIENTS; j++){
                if (j == i || client_list[j] == -1) continue;
                ssize_t sent = 0;
                while (sent < bytes_received){
                    ssize_t n = send(client_list[j], buffer + sent, bytes_received - sent, MSG_NOSIGNAL);
                    if (n == -1 && errno == EINTR) continue;
                    if (n <= 0){
                        if (n == -1) perror("send");
                        else fprintf(stderr, "send returned 0\n");
                        close(client_list[j]);
                        client_list[j] = -1;
                        break;
                    }
                    sent += n;
                }
            }
        }
    }

    for (int i = 0; i < MAX_CLIENTS; i++){
        if (client_list[i] != -1) close(client_list[i]);
    }
    close(listener);
    return 1;
}
