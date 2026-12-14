/*
 * CLIENT dùng select() — vừa gõ lệnh, vừa nhận tin server chủ động gửi tới
 * (tin nhắn chat, thông báo gọi số...). Dùng cho đề có "server đẩy tin".
 * Biên dịch:  gcc -Wall -o client client.c
 * Chạy:       ./client 127.0.0.1 8080
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/select.h>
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
    printf("Da ket noi. Go lenh (QUIT de thoat):\n");

    char buf[BUF_SIZE];
    while (1) {
        /* Theo dõi cùng lúc bàn phím (fd 0) và socket */
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(0, &fds);
        FD_SET(sock, &fds);
        if (select(sock + 1, &fds, NULL, NULL, NULL) == -1)
            break;

        if (FD_ISSET(0, &fds)) { /* người dùng gõ lệnh */
            /* dùng read() chứ không dùng fgets(): fgets có bộ đệm riêng, select() không thấy */
            int n = read(0, buf, sizeof(buf) - 1);
            if (n <= 0)
                break; /* Ctrl+D */
            send(sock, buf, n, 0);
        }
        if (FD_ISSET(sock, &fds)) { /* server gửi tới (phản hồi hoặc tin đẩy) */
            int n = recv(sock, buf, sizeof(buf) - 1, 0);
            if (n <= 0) {
                printf("Server da dong ket noi\n");
                break;
            }
            buf[n] = '\0';
            printf("%s", buf);
            fflush(stdout);
        }
    }
    close(sock);
    return 0;
}
