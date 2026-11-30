#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <dirent.h>

#define PORT 8080

static void Append(char **output, const char *str)
{
    size_t oldlen = *output ? strlen(*output) : 0;
    size_t newlen = oldlen + strlen(str) + 1;
    *output = realloc(*output, newlen);
    memcpy(*output + oldlen, str, newlen - oldlen);
}

static char *BuildDirectoryHTML(const char *path)
{
    DIR *dir = opendir(path);
    if (dir == NULL)
        return NULL;

    char *html = NULL;
    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL)
    {
        char line[1024];
        if (entry->d_type == DT_DIR)
            sprintf(line, "<a href=\"%s/\">[DIR] %s</a><br>", entry->d_name, entry->d_name);
        else
            sprintf(line, "<a href=\"%s?download=1\" download>%s</a><br>", entry->d_name, entry->d_name);
        Append(&html, line);
    }

    closedir(dir);
    return html;
}

static void ServeClient(int client)
{
    char buffer[1024] = {0};
    char method[16] = {0};
    char endpoint[1024] = {0};
    recv(client, buffer, sizeof(buffer) - 1, 0);
    sscanf(buffer, "%15s %1023s", method, endpoint);
    printf("Received request: %s %s\n", method, endpoint);

    char *query = strstr(endpoint, "?download=1");
    if (query != NULL)
    {
        *query = '\0';
        char *file_path = endpoint[0] == '/' ? endpoint + 1 : endpoint;
        FILE *file = fopen(file_path, "rb");
        if (file == NULL)
        {
            const char *response =
                "HTTP/1.1 404 Not Found\r\n"
                "Content-Length: 0\r\n\r\n";
            send(client, response, strlen(response), 0);
            return;
        }

        fseek(file, 0, SEEK_END);
        long file_size = ftell(file);
        rewind(file);

        char *filename = strrchr(file_path, '/');
        filename = filename ? filename + 1 : file_path;

        char header[1024];
        sprintf(header,
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: application/octet-stream\r\n"
                "Content-Disposition: attachment; filename=\"%s\"\r\n"
                "Content-Length: %ld\r\n\r\n",
                filename, file_size);
        send(client, header, strlen(header), 0);

        char file_buffer[1024];
        size_t bytes_read;
        while ((bytes_read = fread(file_buffer, 1, sizeof(file_buffer), file)) > 0)
            send(client, file_buffer, bytes_read, 0);

        fclose(file);
        return;
    }

    char *content = NULL;
    Append(&content, "HTTP/1.1 200 OK\r\n");
    Append(&content, "Content-Type: text/html\r\n\r\n");
    Append(&content, "<h1>Show server directory</h1>");
    Append(&content, "<p>This is a simple HTML page.</p>");

    char *directory_path = endpoint[0] == '/' ? endpoint + 1 : endpoint;
    if (*directory_path == '\0')
        directory_path = ".";
    char *directory_html = BuildDirectoryHTML(directory_path);
    if (directory_html != NULL)
    {
        Append(&content, directory_html);
        free(directory_html);
    }

    send(client, content, strlen(content), 0);
    free(content);
}

int main(void)
{
    int listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr.s_addr = htonl(INADDR_ANY)
    };
    int opt = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    bind(listener, (struct sockaddr *)&addr, sizeof(addr));
    listen(listener, 5);
    signal(SIGCHLD, SIG_IGN);

    printf("Server listening on port %d\n", PORT);

    while (1)
    {
        int client = accept(listener, NULL, NULL);
        if (client == -1)
            continue;

        pid_t pid = fork();
        if (pid == 0)
        {
            close(listener);
            ServeClient(client);
            close(client);
            exit(0);
        }

        close(client);
    }
}
