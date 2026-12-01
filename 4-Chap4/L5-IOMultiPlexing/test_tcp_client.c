#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netdb.h>
#include <string.h>
#include <errno.h>
#include <arpa/inet.h>

int main(int argc, char *argv[]){
    // Tạo Socket TCP
    int client_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    // Tạo địa chỉ và cổng của server mà client muốn kết nối
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Kết nối đến server
    int res = connect(client_socket, (struct sockaddr*)&addr, sizeof(addr));
    if (res == -1) {
        perror("connect");
        close(client_socket);
        exit(EXIT_FAILURE);     
    }

    char buffer[1024];

    int n = recv(client_socket, buffer, sizeof(buffer) - 1, 0);

    if (n > 0) {
        buffer[n] = '\0';
        printf("%s", buffer);
    }

    close(client_socket);
    return 0;   
}