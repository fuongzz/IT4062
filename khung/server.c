/*
 * KHUNG SERVER TCP DÙNG select() — dùng chung cho các đề "đăng nhập + chiếm/trả tài nguyên"
 *
 * Biên dịch:  gcc -Wall -o server server.c
 * Chạy:       ./server 8080          (không truyền cổng thì mặc định 8080)
 * Thử nhanh:  nc 127.0.0.1 8080      hoặc ./client
 *
 * Khi đổi đề, thường chỉ cần sửa 3 chỗ có đánh dấu  >>> ĐỔI THEO ĐỀ <<<
 *   1. Danh sách tài khoản + số lượng tài nguyên
 *   2. Các hàm handle_xxx nghiệp vụ (PARK/LEAVE/MY_SLOT ở đề bãi xe)
 *   3. Bảng điều hướng lệnh trong handle_command()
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

/* ===================== DỮ LIỆU ===================== */

/* >>> ĐỔI THEO ĐỀ <<<  số tài nguyên (vị trí đỗ, phòng, ghế...) đánh số 1..MAX_RES */
#define MAX_RES 20

typedef struct {
    char user[32];
    char pass[32];
    int online; /* 1 = đang đăng nhập ở một client */
    int res;    /* tài nguyên đang giữ, -1 = chưa giữ */
} Account;

/* >>> ĐỔI THEO ĐỀ <<<  tài khoản khởi tạo sẵn */
Account accounts[] = {
    {"user01", "123456", 0, -1},
    {"user02", "123456", 0, -1},
    {"user03", "123456", 0, -1},
};
#define MAX_ACCOUNTS ((int)(sizeof(accounts) / sizeof(accounts[0])))

typedef struct {
    int fd;  /* -1 = ô trống */
    int acc; /* chỉ số tài khoản đã đăng nhập, -1 = chưa đăng nhập */
} Client;

Client clients[MAX_CLIENTS];
int owner[MAX_RES + 1]; /* owner[k] = chỉ số tài khoản đang giữ tài nguyên k, -1 = trống */

/* ===================== HÀM TIỆN ÍCH ===================== */

/* Gửi phản hồi kiểu printf: reply(fd, "200 OK %d\n", slot); */
void reply(int fd, const char *fmt, ...)
{
    char out[BUF_SIZE];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(out, sizeof(out), fmt, ap);
    va_end(ap);
    send(fd, out, strlen(out), 0);
}

/* Trả 1 (và gửi 401) nếu client chưa đăng nhập */
int need_login(int i)
{
    if (clients[i].acc == -1) {
        reply(clients[i].fd, "401 UNAUTHORIZED\n");
        return 1;
    }
    return 0;
}

/* Giải phóng tài khoản + tài nguyên mà client i đang giữ (dùng cho LOGOUT, QUIT, mất kết nối) */
void release_account(int i)
{
    int a = clients[i].acc;
    if (a == -1)
        return;
    if (accounts[a].res != -1) {
        owner[accounts[a].res] = -1;
        accounts[a].res = -1;
    }
    accounts[a].online = 0;
    clients[i].acc = -1;
}

/* Đóng kết nối client i và dọn sạch */
void drop_client(int i)
{
    printf("Client fd=%d ngat ket noi\n", clients[i].fd);
    release_account(i);
    close(clients[i].fd);
    clients[i].fd = -1;
}

/* ===================== LỆNH CHUNG ===================== */

void handle_login(int i, char *user, char *pass)
{
    int fd = clients[i].fd;
    if (clients[i].acc != -1) {
        reply(fd, "409 CONFLICT ALREADY_LOGGED_IN\n");
        return;
    }
    for (int a = 0; a < MAX_ACCOUNTS; a++) {
        if (strcmp(accounts[a].user, user) == 0 && strcmp(accounts[a].pass, pass) == 0) {
            if (accounts[a].online) {
                reply(fd, "409 CONFLICT ACCOUNT_IN_USE\n");
                return;
            }
            accounts[a].online = 1;
            clients[i].acc = a;
            reply(fd, "200 OK\n");
            return;
        }
    }
    reply(fd, "401 UNAUTHORIZED\n");
}

void handle_logout(int i)
{
    if (need_login(i))
        return;
    release_account(i);
    reply(clients[i].fd, "200 OK\n");
}

/* LIST -> 200 OK 1:FREE,2:OCCUPIED,...,20:FREE */
void handle_list(int i)
{
    if (need_login(i))
        return;
    char out[BUF_SIZE] = "200 OK ";
    char item[32];
    for (int k = 1; k <= MAX_RES; k++) {
        snprintf(item, sizeof(item), "%d:%s%s", k,
                 owner[k] == -1 ? "FREE" : "OCCUPIED",
                 k < MAX_RES ? "," : "\n");
        strcat(out, item);
    }
    reply(clients[i].fd, "%s", out);
}

/* ===================== LỆNH NGHIỆP VỤ  >>> ĐỔI THEO ĐỀ <<< ===================== */

/* PARK <slot>: chiếm tài nguyên */
void handle_take(int i, int k)
{
    int fd = clients[i].fd;
    if (need_login(i))
        return;
    int a = clients[i].acc;
    if (k < 1 || k > MAX_RES) {
        reply(fd, "400 BAD_REQUEST\n");
        return;
    }
    if (accounts[a].res != -1) {
        reply(fd, "409 CONFLICT ALREADY_PARKED\n");
        return;
    }
    if (owner[k] != -1) {
        reply(fd, "409 CONFLICT SLOT_OCCUPIED\n");
        return;
    }
    owner[k] = a;
    accounts[a].res = k;
    reply(fd, "200 OK %d\n", k);
}

/* LEAVE <slot>: trả tài nguyên của chính mình */
void handle_release(int i, int k)
{
    int fd = clients[i].fd;
    if (need_login(i))
        return;
    int a = clients[i].acc;
    if (k < 1 || k > MAX_RES) {
        reply(fd, "400 BAD_REQUEST\n");
        return;
    }
    if (owner[k] != a) {
        reply(fd, "409 CONFLICT NOT_YOUR_SLOT\n");
        return;
    }
    owner[k] = -1;
    accounts[a].res = -1;
    reply(fd, "200 OK %d\n", k);
}

/* MY_SLOT: xem tài nguyên đang giữ */
void handle_mine(int i)
{
    int fd = clients[i].fd;
    if (need_login(i))
        return;
    int a = clients[i].acc;
    if (accounts[a].res == -1)
        reply(fd, "409 CONFLICT NO_SLOT\n");
    else
        reply(fd, "200 OK %d\n", accounts[a].res);
}

/* ===================== ĐIỀU HƯỚNG LỆNH ===================== */

/* Xử lý 1 dòng lệnh. Trả 1 nếu client đã bị đóng (QUIT), 0 nếu vẫn kết nối. */
int handle_command(int i, char *line)
{
    int fd = clients[i].fd;
    char cmd[32], p1[32], p2[32], extra[2];
    int n = sscanf(line, "%31s %31s %31s %1s", cmd, p1, p2, extra);
    if (n < 1)
        return 0; /* dòng trống: bỏ qua */
    int args = n - 1; /* số tham số sau tên lệnh */

    /* >>> ĐỔI THEO ĐỀ <<<  thêm/bớt/đổi tên lệnh ở đây */
    if (strcmp(cmd, "LOGIN") == 0 && args == 2)
        handle_login(i, p1, p2);
    else if (strcmp(cmd, "LOGOUT") == 0 && args == 0)
        handle_logout(i);
    else if (strcmp(cmd, "LIST") == 0 && args == 0)
        handle_list(i);
    else if (strcmp(cmd, "PARK") == 0 && args == 1)
        handle_take(i, atoi(p1));
    else if (strcmp(cmd, "LEAVE") == 0 && args == 1)
        handle_release(i, atoi(p1));
    else if (strcmp(cmd, "MY_SLOT") == 0 && args == 0)
        handle_mine(i);
    else if (strcmp(cmd, "QUIT") == 0 && args == 0) {
        reply(fd, "200 OK\n");
        drop_client(i);
        return 1;
    }
    else
        reply(fd, "400 BAD_REQUEST\n");
    return 0;
}

/* ===================== MAIN: socket + select ===================== */

int main(int argc, char *argv[])
{
    int port = argc > 1 ? atoi(argv[1]) : 8080;

    for (int i = 0; i < MAX_CLIENTS; i++) {
        clients[i].fd = -1;
        clients[i].acc = -1;
    }
    for (int k = 0; k <= MAX_RES; k++)
        owner[k] = -1;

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
                reply(cfd, "500 SERVER_ERROR\n");
                close(cfd);
            } else {
                clients[i].fd = cfd;
                clients[i].acc = -1;
                printf("Client fd=%d ket noi (o %d)\n", cfd, i);
            }
        }

        /* 4. Client gửi dữ liệu hoặc ngắt kết nối */
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (clients[i].fd == -1 || !FD_ISSET(clients[i].fd, &fds))
                continue;

            char buf[BUF_SIZE];
            int n = recv(clients[i].fd, buf, sizeof(buf) - 1, 0);
            if (n <= 0) {
                drop_client(i); /* mất kết nối: tự giải phóng tài khoản + tài nguyên */
                continue;
            }
            buf[n] = '\0';

            /* Một lần recv có thể chứa nhiều dòng: tách theo \n và xử lý từng dòng */
            char *save;
            for (char *line = strtok_r(buf, "\r\n", &save); line; line = strtok_r(NULL, "\r\n", &save)) {
                printf("fd=%d gui: %s\n", clients[i].fd, line);
                if (handle_command(i, line))
                    break; /* client đã QUIT */
            }
        }
    }
    close(listener);
    return 0;
}
