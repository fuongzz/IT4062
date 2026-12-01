#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define MAX_CLIENTS 32

int main(int argc, char *argv[])
{
    // argc: số đối số truyền vào
    // argv: mảng chứa các đối số truyền vào
    // khi chạy ./server 8080 thì argc = 2, argv[0] = "./server", argv[1] = "8080"
    int listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == -1)
    {
        perror("socket");
        return 1;
    }

    int opt = 1;
    if (setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1)
    {
        perror("setsockopt");
        close(listener);
        return 1;
    }

    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = INADDR_ANY;
    if (bind(listener, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1 ||
        listen(listener, 5) == -1)
    {
        perror("bind or listen");
        close(listener);
        return 1;
    }

    printf("server listening on port 8080...\n");

    // kết nối 1 client vào server
    /*
        int client = accept(listener, NULL, NULL);
        printf("Client connected\n");

        send(client, "200 OK\n", 7, 0);

        close(client);
        close(listener);
        return 0;*/

    // kết nối N client vào server

    int clients[MAX_CLIENTS];

    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        clients[i] = -1;
    }

    // clients[i] == -1 → slot trống
    // clients[i] >= 0  → fd của client đang kết nối

    while (1)
    {
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(listener, &read_fds);
        int max_fd = listener;
        for (int i = 0; i < MAX_CLIENTS; i++)
        {
            if (clients[i] != -1)
            {
                FD_SET(clients[i], &read_fds);
                if (clients[i] > max_fd)
                {
                    max_fd = clients[i];
                }
            }
        }

        if (select(max_fd + 1, &read_fds, NULL, NULL, NULL) == -1)
        {
            if (errno == EINTR)
                continue;
            perror("select");
            break;
        }

        // A: nhận kết nối mới
        if (FD_ISSET(listener, &read_fds))
        {
            int client = accept(listener, NULL, NULL);

            if (client >= 0)
            {
                int i;

                for (i = 0; i < MAX_CLIENTS; i++)
                {
                    if (clients[i] == -1)
                    {
                        break;
                    }
                }

                if (i == MAX_CLIENTS)
                {
                    send(client, "503 SERVER_BUSY\n", 16, 0);
                    close(client);
                }
                else
                {
                    clients[i] = client;
                    send(client, "200 OK\n", 7, 0);
                    printf("Client %d connected, slot %d\n", client, i);
                }
            }
        }

        // B: nhận dữ liệu hoặc phát hiện client đóng kết nối
        for (int i = 0; i < MAX_CLIENTS; i++)
        {
            int client = clients[i];

            if (client == -1)
            {
                continue;
            }

            if (FD_ISSET(client, &read_fds))
            {
                char buffer[1024];
                int n = recv(client, buffer, sizeof(buffer) - 1, 0);

                if (n <= 0)
                {
                    printf("Client %d disconnected\n", client);
                    close(client);
                    clients[i] = -1;
                }
                else
                {
                    buffer[n] = '\0';
                    printf("Client %d sent: %s\n", client, buffer);
                }
            }
        }
    }
}
