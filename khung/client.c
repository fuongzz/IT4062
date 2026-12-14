#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define BUF_SIZE 1024

int main(int argc, char *argv[])
{
    const char *ip = argc > 1 ? argv[1] : "127.0.0.1";
    int port = argc > 2 ? atoi(argv[2]) : 8080;

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, ip, &addr.sin_addr);

    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("connect");
        return 1;
    }
    printf("Da ket noi %s:%d. Go lenh (QUIT de thoat):\n", ip, port);

    char line[BUF_SIZE], resp[BUF_SIZE];
    while (1) {
        printf("> ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL)
            break; /* Ctrl+D */
        if (line[0] == '\n')
            continue; /* bỏ qua dòng trống */

        send(sock, line, strlen(line), 0);

        int n = recv(sock, resp, sizeof(resp) - 1, 0);
        if (n <= 0) {
            printf("Server da dong ket noi\n");
            break;
        }
        resp[n] = '\0';
        printf("%s", resp);

        if (strncmp(line, "QUIT", 4) == 0)
            break;
    }
    close(sock);
    return 0;
}
