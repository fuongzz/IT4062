#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>

#define MAX_CLIENTS 32
#define MAX_SLOTS 20
#define MAX_ACCOUNTS 3

// Tài khoản user gồm:
typedef struct
{
    char username[32];
    char password[32];
    int logged_in;
    int slot;
} Account;

Account account[] = {
    {"user01", "123456", 0, -1},
    {"user02", "123456", 0, -1},
    {"user03", "123456", 0, -1}};

typedef struct
{
    int fd;
    int account_id;
} Client;

Client clients[MAX_CLIENTS];

int parking_slots[MAX_SLOTS];

Account accounts[MAX_ACCOUNTS];

void init_data()
{
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        clients[i].fd = -1;
        clients[i].account_id = -1;
    }

    for (int i = 0; i < MAX_SLOTS; i++)
    {
        parking_slots[i] = -1;
    }
}

void handle_park(int i, int slot)
{
    int fd = clients[i].fd;
    int id = clients[i].account_id;

    // 1. Kiem tra vi tri hop le
    if (slot < 1 || slot > MAX_SLOTS)
    {
        send(fd, "400 BAD REQUEST\n", 16, 0);
        return;
    }
    // 2. Kiem tra dang nhap
    if (id == -1)
    {
        send(fd, "401 UNAUTHORIZED\n", 17, 0);
        return;
    }
    // 3. Kiem tra da co cho domixi chua
    if (accounts[id].slot != 1)
    {
        send(fd, "409 CONFLICT\n", 13, 0);
        return;
    }

    // 4. Kiem tra vi tri con trong khong
    if (parking_slots[slot - 1] != -1)
    {
        send(fd, "409 CONFLICT SLOT_OCCUPIED\n", 27, 0);
        return;
    }

    // 5. Cap nhat data
    parking_slots[slot - 1] = id;
    accounts[id].slot = slot;

    // 6. Phan hoi
    char response[64];

    snprintf(response, sizeof(response), "200 OK %d\n", slot);

    send(fd, response, strlen(response), 0);
}

void reply(int fd, const char *message){
    send(fd, message, strlen(message), 0);
}

void handle_login(int i, char *username, char *password){
    int fd = clients[i].fd;
    
    // 1. Kiem tra client da login hay chua
    if (clients[i].account_id != -1){
        reply(fd, "409 CONFLICT\n");
        return;
    }

    // 2. Tim tai khoan trong LIST
    for (int j = 0; j < MAX_ACCOUNTS; j++){
        if (strcmp(account[j].username, username) == 0 && strcmp(account[j].password, password) == 0){
            // 3. Kiem tra tai khoan dang online
            if (account[j].logged_in == 1){
                reply(fd, "409 CONFLICT\n");
                return;
            }

            // 4. Cap nhat trang thai
            account[j].logged_in = 1;
            clients[i].account_id = j;

            reply(fd, "200 OK\n");
            return;
        }
    }

    // 5. Khong tim thay tai khoan

    reply(fd, "401 UNAUTHORIZED\n");
}





void handle_list(int i){
    int fd = clients[i].fd;

    // Kiem tra dang nhap
    if (clients[i].account_id == -1){
        reply(fd, "401 UNAUTHORIZED\n");
        return;
    }

    char response[1024] = "200 OK";
    char temp[32];

    for (int j = 0; j < MAX_SLOTS; j++){
        if (parking_slots[j] == -1){
            sprintf(temp, "%d: FREE", j + 1);
        } else {
            sprintf(temp, "%d: OCCUPIED", j + 1);
        }
        strcat(response, temp);

        if(j < MAX_SLOTS - 1){
            strcat(response, ",");
        }

        strcat(response, "\n");
        reply(fd, response);
    }



}

int main()
{
    init_data();

    int parking_slots[MAX_SLOTS];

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

    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        clients[i].fd = -1;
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
            if (clients[i].fd != -1)
            {
                FD_SET(clients[i].fd, &read_fds);
                if (clients[i].fd > max_fd)
                {
                    max_fd = clients[i].fd;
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
                    if (clients[i].fd == -1)
                    {
                        break;
                    }
                }

                if (i == MAX_CLIENTS)
                {
                    send(client, "500 SERVER_BUSY\n", 16, 0);
                    close(client);
                }
                else
                {
                    clients[i].fd = client;
                    send(client, "200 OK\n", 7, 0);
                    printf("Client %d connected, slot %d\n", client, i);
                }
            }
        }

        // B: nhận dữ liệu hoặc phát hiện client đóng kết nối
        for (int i = 0; i < MAX_CLIENTS; i++)
        {
            int client = clients[i].fd;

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
                    clients[i].fd = -1;
                }
                else
                {
                    buffer[n] = '\0';
                    printf("Client %d sent: %s\n", client, buffer);

                    //  câu lệnh của client:
                    char command[32];
                    char param1[32];
                    char param2[32];
                    char extra[2];

                    int count = sscanf(
                        buffer,
                        "%31s %31s %31s %1s",
                        command,
                        param1,
                        param2,
                        extra);

                    if (strcmp(command, "LOGIN") == 0)
                    {
                        // xu ly login
                        if (count != 3){
                            reply(client, "400 BAD_REQUEST\n");
                        }
                        else {
                            handle_login(i, param1, param2);
                        }
                    }
                    else if (strcmp(command, "PARK") == 0)
                    {
                        // xu ly parking
                    }
                    else if (strcmp(command, "LIST") == 0)
                    {
                        if (count != 1){
                            reply(client, "400 BAD_REQUEST\n");
                        }
                        else{
                            handle_list(i);
                        }
                    }
                }
            }
        }
    }
}