/*
 * CLIENT — gõ lệnh, gửi lên server, đọc và in phản hồi.
 * Biên dịch:  gcc -Wall -o client client.c
 * Chạy:       ./client 127.0.0.1 8080
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define BUF_SIZE 1024

/* >>> ĐỔI THEO ĐỀ <<< */
#define GREETING 1 /* 1 nếu server gửi "200 OK" ngay khi kết nối */
const char *MULTI_LINE_CMDS[] = {"ITEMS", NULL}; /* lệnh có phản hồi nhiều dòng, kết thúc bằng END */

/* Đọc đúng 1 dòng (bỏ \n) từ socket. Trả -1 nếu server đóng kết nối. */
char rbuf[BUF_SIZE];
int rlen = 0;
int recv_line(int sock, char *out)
{
    while (1) {
        char *nl = memchr(rbuf, '\n', rlen);
        if (nl) {
            int len = nl - rbuf;
            memcpy(out, rbuf, len);
            out[len] = '\0';
            if (len > 0 && out[len - 1] == '\r')
                out[len - 1] = '\0';
            rlen -= len + 1;
            memmove(rbuf, nl + 1, rlen);
            return len;
        }
        int n = recv(sock, rbuf + rlen, BUF_SIZE - rlen, 0);
        if (n <= 0)
            return -1;
        rlen += n;
    }
}

int is_multi_line(const char *line)
{
    char cmd[32] = "";
    sscanf(line, "%31s", cmd);
    for (int k = 0; MULTI_LINE_CMDS[k]; k++)
        if (strcmp(cmd, MULTI_LINE_CMDS[k]) == 0)
            return 1;
    return 0;
}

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

    char line[BUF_SIZE], resp[BUF_SIZE];
    if (GREETING) {
        if (recv_line(sock, resp) < 0)
            return 1;
        printf("%s\n", resp);
    }

    while (1) {
        printf("> ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL)
            break;
        if (line[0] == '\n')
            continue;
        send(sock, line, strlen(line), 0);

        if (recv_line(sock, resp) < 0) {
            printf("Server da dong ket noi\n");
            break;
        }
        printf("%s\n", resp);

        /* Phản hồi nhiều dòng: đọc tiếp đến END */
        if (is_multi_line(line) && strncmp(resp, "200", 3) == 0) {
            while (recv_line(sock, resp) >= 0) {
                printf("%s\n", resp);
                if (strcmp(resp, "END") == 0)
                    break;
            }
        }

        if (strncmp(line, "QUIT", 4) == 0)
            break;
    }
    close(sock);
    return 0;
}
