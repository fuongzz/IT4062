/*
 * BIẾN THỂ 10 — ĐĂNG KÝ TÀI KHOẢN (xem DE.md)
 * Điểm khác khung: danh sách tài khoản THAY ĐỔI lúc chạy (REGISTER thêm mới, mã 201 CREATED);
 * đổi mật khẩu; LOGOUT; USERS hiển thị ai đang online.
 * Biên dịch: gcc -Wall -o server server.c     Chạy: ./server 8080
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <errno.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define MAX_CLIENTS 32
#define BUF_SIZE 1024

typedef struct {
    int fd;              /* -1 = ô trống */
    int acc;             /* chỉ số tài khoản đã đăng nhập, -1 = chưa đăng nhập */
    char inbuf[BUF_SIZE]; /* dữ liệu đã nhận nhưng chưa đủ 1 dòng */
    int inlen;
} Client;

Client clients[MAX_CLIENTS];

/* Gửi phản hồi kiểu printf: reply(fd, "200 OK %d\n", x); */
void reply(int fd, const char *fmt, ...)
{
    char out[BUF_SIZE];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(out, sizeof(out), fmt, ap);
    va_end(ap);
    send(fd, out, strlen(out), 0);
}

int need_login(int i);    /* định nghĩa ở cuối file */
void drop_client(int i);  /* định nghĩa ở cuối file */

/* Đọc số nguyên dương từ chuỗi. Trả -1 nếu không phải số nguyên dương ("abc", "5x", "0", "-3") */
int parse_pos(const char *s)
{
    char *end;
    long v = strtol(s, &end, 10);
    if (end == s || *end != '\0' || v <= 0 || v > 1000000000)
        return -1;
    return (int)v;
}

/* ===================== CẤU HÌNH + DỮ LIỆU  >>> ĐỔI THEO ĐỀ <<< ===================== */
#define GREETING 0
#define BUSY_REPLY "500 SERVER_ERROR\n"
#define NOT_LOGGED_IN_REPLY "401 UNAUTHORIZED\n"

#define MAX_ACCOUNTS 20

typedef struct {
    char user[32];
    char pass[32];
    int online;
} Account;

/* Mảng cố định 20 chỗ, num_accounts = số tài khoản đang có */
Account accounts[MAX_ACCOUNTS] = {
    {"user01", "123456", 0},
    {"user02", "123456", 0},
};
int num_accounts = 2;

void init_data(void) {}

void release_account(int i)
{
    int a = clients[i].acc;
    if (a == -1)
        return;
    accounts[a].online = 0;
    clients[i].acc = -1;
}

int find_account(char *user)
{
    for (int a = 0; a < num_accounts; a++)
        if (strcmp(accounts[a].user, user) == 0)
            return a;
    return -1;
}

/* ===================== XỬ LÝ LỆNH ===================== */

/* REGISTER <user> <pass> -> 201 CREATED */
void handle_register(int i, char *user, char *pass)
{
    int fd = clients[i].fd;
    if (find_account(user) != -1) {
        reply(fd, "409 CONFLICT USER_EXISTS\n");
        return;
    }
    if (num_accounts == MAX_ACCOUNTS) {
        reply(fd, "500 SERVER_ERROR FULL\n");
        return;
    }
    strcpy(accounts[num_accounts].user, user);
    strcpy(accounts[num_accounts].pass, pass);
    accounts[num_accounts].online = 0;
    num_accounts++;
    reply(fd, "201 CREATED\n");
}

void handle_login(int i, char *user, char *pass)
{
    int fd = clients[i].fd;
    if (clients[i].acc != -1) {
        reply(fd, "409 CONFLICT ALREADY_LOGGED_IN\n");
        return;
    }
    int a = find_account(user);
    if (a == -1 || strcmp(accounts[a].pass, pass) != 0) {
        reply(fd, "401 UNAUTHORIZED\n");
        return;
    }
    if (accounts[a].online) {
        reply(fd, "409 CONFLICT ACCOUNT_IN_USE\n");
        return;
    }
    accounts[a].online = 1;
    clients[i].acc = a;
    reply(fd, "200 OK\n");
}

void handle_logout(int i)
{
    if (need_login(i))
        return;
    release_account(i);
    reply(clients[i].fd, "200 OK\n");
}

/* CHPASS <old> <new> */
void handle_chpass(int i, char *old_pass, char *new_pass)
{
    int fd = clients[i].fd;
    if (need_login(i))
        return;
    int a = clients[i].acc;
    if (strcmp(accounts[a].pass, old_pass) != 0) {
        reply(fd, "401 UNAUTHORIZED WRONG_PASSWORD\n");
        return;
    }
    strcpy(accounts[a].pass, new_pass);
    reply(fd, "200 OK\n");
}

/* USERS -> 200 OK user01:ONLINE,user02:OFFLINE,... */
void handle_users(int i)
{
    if (need_login(i))
        return;
    char out[BUF_SIZE] = "200 OK ";
    char item[64];
    for (int a = 0; a < num_accounts; a++) {
        snprintf(item, sizeof(item), "%s:%s%s", accounts[a].user,
                 accounts[a].online ? "ONLINE" : "OFFLINE",
                 a < num_accounts - 1 ? "," : "\n");
        strcat(out, item);
    }
    reply(clients[i].fd, "%s", out);
}

int handle_command(int i, char *line)
{
    int fd = clients[i].fd;
    char cmd[32], p1[32], p2[32], extra[2];
    int n = sscanf(line, "%31s %31s %31s %1s", cmd, p1, p2, extra);
    if (n < 1)
        return 0;
    int args = n - 1;

    if (strcmp(cmd, "REGISTER") == 0 && args == 2)
        handle_register(i, p1, p2);
    else if (strcmp(cmd, "LOGIN") == 0 && args == 2)
        handle_login(i, p1, p2);
    else if (strcmp(cmd, "LOGOUT") == 0 && args == 0)
        handle_logout(i);
    else if (strcmp(cmd, "CHPASS") == 0 && args == 2)
        handle_chpass(i, p1, p2);
    else if (strcmp(cmd, "USERS") == 0 && args == 0)
        handle_users(i);
    else if (strcmp(cmd, "QUIT") == 0 && args == 0) {
        reply(fd, "200 OK\n");
        drop_client(i);
        return 1;
    }
    else
        reply(fd, "400 BAD_REQUEST\n");
    return 0;
}

/* ===================== PHẦN CHUNG (giống nhau ở mọi đề, không cần sửa) ===================== */

/* Trả 1 (và gửi lỗi chưa đăng nhập) nếu client chưa LOGIN */
int need_login(int i)
{
    if (clients[i].acc == -1) {
        reply(clients[i].fd, NOT_LOGGED_IN_REPLY);
        return 1;
    }
    return 0;
}

/* Đóng kết nối client i và dọn sạch (QUIT hoặc mất kết nối) */
void drop_client(int i)
{
    printf("Client fd=%d ngat ket noi\n", clients[i].fd);
    release_account(i);
    close(clients[i].fd);
    clients[i].fd = -1;
    clients[i].acc = -1;
    clients[i].inlen = 0;
}

int main(int argc, char *argv[])
{
    int port = argc > 1 ? atoi(argv[1]) : 8080;

    for (int i = 0; i < MAX_CLIENTS; i++) {
        clients[i].fd = -1;
        clients[i].acc = -1;
        clients[i].inlen = 0;
    }
    init_data();

    int listener = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;
    if (bind(listener, (struct sockaddr *)&addr, sizeof(addr)) == -1 || listen(listener, 10) == -1) {
        perror("bind/listen");
        return 1;
    }
    printf("Server dang chay o cong %d...\n", port);

    while (1) {
        /* 1. Gom các fd cần theo dõi */
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(listener, &fds);
        int max_fd = listener;
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (clients[i].fd != -1) {
                FD_SET(clients[i].fd, &fds);
                if (clients[i].fd > max_fd)
                    max_fd = clients[i].fd;
            }
        }

        /* 2. Chờ có sự kiện */
        if (select(max_fd + 1, &fds, NULL, NULL, NULL) == -1) {
            if (errno == EINTR)
                continue;
            perror("select");
            break;
        }

        /* 3. Có kết nối mới */
        if (FD_ISSET(listener, &fds)) {
            int cfd = accept(listener, NULL, NULL);
            int i = 0;
            while (i < MAX_CLIENTS && clients[i].fd != -1)
                i++;
            if (i == MAX_CLIENTS) {
                reply(cfd, BUSY_REPLY);
                close(cfd);
            } else {
                clients[i].fd = cfd;
                clients[i].acc = -1;
                clients[i].inlen = 0;
                printf("Client fd=%d ket noi (o %d)\n", cfd, i);
                if (GREETING)
                    reply(cfd, "200 OK\n");
            }
        }

        /* 4. Client gửi dữ liệu hoặc ngắt kết nối */
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (clients[i].fd == -1 || !FD_ISSET(clients[i].fd, &fds))
                continue;

            Client *c = &clients[i];
            int n = recv(c->fd, c->inbuf + c->inlen, BUF_SIZE - 1 - c->inlen, 0);
            if (n <= 0) {
                drop_client(i); /* mất kết nối: tự giải phóng */
                continue;
            }
            c->inlen += n;
            c->inbuf[c->inlen] = '\0';

            /* Xử lý từng dòng hoàn chỉnh (có \n). Phần dở dang giữ lại chờ lần recv sau
               -> đúng cả khi 1 lệnh bị chia nhỏ hoặc nhiều lệnh bị gộp trong 1 lần recv */
            char *start = c->inbuf, *nl;
            int closed = 0;
            while ((nl = strchr(start, '\n')) != NULL) {
                *nl = '\0';
                if (nl > start && nl[-1] == '\r')
                    nl[-1] = '\0';
                printf("fd=%d gui: %s\n", c->fd, start);
                if (handle_command(i, start)) {
                    closed = 1; /* client đã QUIT */
                    break;
                }
                start = nl + 1;
            }
            if (closed)
                continue;
            c->inlen = strlen(start);
            memmove(c->inbuf, start, c->inlen + 1);
            if (c->inlen >= BUF_SIZE - 1)
                c->inlen = 0; /* dòng quá dài: bỏ */
        }
    }
    close(listener);
    return 0;
}
