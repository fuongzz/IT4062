#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>

typedef struct client_list{
    int client;
    char nickname[50];
    struct client_list *next;
} client_list;

client_list *client_head = NULL;
client_list *room_op = NULL;
char room_topic[256] = "";
char room_topic_by[50] = "";
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

void send_line(int fd, char *line){
    char out[1300];
    snprintf(out, sizeof(out), "%s\r\n", line);
    int len = strlen(out);
    int sent = 0;
    while(sent < len){
        int k = send(fd, out + sent, len - sent, 0);
        if(k <= 0) return;
        sent += k;
    }
}

void broadcast(client_list *except, char *line){
    for(client_list *c = client_head; c != NULL; c = c->next){
        if(c != except && c->nickname[0] != '\0'){
            send_line(c->client, line);
        }
    }
}

client_list *find_by_nickname(char *nickname){
    for(client_list *c = client_head; c != NULL; c = c->next){
        if(c->nickname[0] != '\0' && strcmp(c->nickname, nickname) == 0) return c;
    }
    return NULL;
}

void leave_room(client_list *c){
    c->nickname[0] = '\0';
    if(room_op != c) return;

    room_op = NULL;
    for(client_list *x = client_head; x != NULL; x = x->next){
        if(x->nickname[0] != '\0'){
            room_op = x;
            break;
        }
    }
    if(room_op != NULL){
        char out[1200];
        snprintf(out, sizeof(out), "OP %s", room_op->nickname);
        broadcast(NULL, out);
    } else {
        room_topic[0] = '\0';
        room_topic_by[0] = '\0';
    }
}

void remove_client(client_list *c){
    if(client_head == c){
        client_head = c->next;
    } else {
        client_list *current = client_head;
        while(current != NULL && current->next != c){
            current = current->next;
        }
        if(current != NULL) current->next = c->next;
    }
    if(room_op == c) room_op = NULL;
    free(c);
}

void *handle_client(void *arg){
    client_list *me = (client_list *)arg;
    int fd = me->client;
    char buffer[1024];
    char out[1200];
    int len = 0;
    int quit = 0;

    while(!quit){
        int n = recv(fd, buffer + len, sizeof(buffer) - 1 - len, 0);
        if(n <= 0) break;
        len += n;
        buffer[len] = '\0';

        char *line = buffer;
        char *end;
        while(!quit && (end = strchr(line, '\n')) != NULL){
            *end = '\0';
            if(end > line && *(end - 1) == '\r') *(end - 1) = '\0';

            char *args = strchr(line, ' ');
            if(args != NULL){
                *args = '\0';
                args++;
            } else {
                args = line + strlen(line);
            }

            pthread_mutex_lock(&lock);

            if(strcmp(line, "JOIN") == 0){
                int valid = strlen(args) > 0 && strlen(args) < 50;
                for(int i = 0; args[i] != '\0'; i++){
                    if(!((args[i] >= 'a' && args[i] <= 'z') || (args[i] >= '0' && args[i] <= '9'))) valid = 0;
                }
                if(me->nickname[0] != '\0'){
                    send_line(fd, "999 UNKNOWN ERROR");
                } else if(!valid){
                    send_line(fd, "201 INVALID NICK NAME");
                } else if(find_by_nickname(args) != NULL){
                    send_line(fd, "200 NICKNAME IN USE");
                } else {
                    strcpy(me->nickname, args);
                    if(room_op == NULL) room_op = me;
                    printf("[%d] JOIN %s\n", fd, me->nickname);

                    snprintf(out, sizeof(out), "JOIN %s", me->nickname);
                    broadcast(me, out);

                    send_line(fd, "100 OK");
                    if(room_topic[0] != '\0'){
                        snprintf(out, sizeof(out), "TOPIC %s %s", room_topic_by, room_topic);
                        send_line(fd, out);
                    }
                    for(client_list *c = client_head; c != NULL; c = c->next){
                        if(c->nickname[0] == '\0') continue;
                        if(c != me){
                            snprintf(out, sizeof(out), "JOIN %s", c->nickname);
                            send_line(fd, out);
                        }
                        if(c == room_op){
                            snprintf(out, sizeof(out), "OP %s", c->nickname);
                            send_line(fd, out);
                        }
                    }
                }
            } else if(strcmp(line, "MSG") == 0){
                if(me->nickname[0] == '\0' || args[0] == '\0'){
                    send_line(fd, "999 UNKNOWN ERROR");
                } else {
                    snprintf(out, sizeof(out), "MSG %s %s", me->nickname, args);
                    broadcast(me, out);
                    send_line(fd, "100 OK");
                }
            } else if(strcmp(line, "PMSG") == 0){
                char *message = strchr(args, ' ');
                if(message != NULL){
                    *message = '\0';
                    message++;
                }
                if(me->nickname[0] == '\0' || message == NULL || args[0] == '\0' || message[0] == '\0'){
                    send_line(fd, "999 UNKNOWN ERROR");
                } else {
                    client_list *target = find_by_nickname(args);
                    if(target == NULL){
                        send_line(fd, "202 UNKNOWN NICKNAME");
                    } else {
                        snprintf(out, sizeof(out), "PMSG %s %s", me->nickname, message);
                        send_line(target->client, out);
                        send_line(fd, "100 OK");
                    }
                }
            } else if(strcmp(line, "OP") == 0){
                client_list *target = find_by_nickname(args);
                if(me->nickname[0] == '\0' || me != room_op){
                    send_line(fd, "203 DENIED");
                } else if(args[0] == '\0'){
                    send_line(fd, "999 UNKNOWN ERROR");
                } else if(target == NULL){
                    send_line(fd, "202 UNKNOWN NICKNAME");
                } else {
                    if(target != me){
                        room_op = target;
                        snprintf(out, sizeof(out), "OP %s", target->nickname);
                        broadcast(me, out);
                    }
                    send_line(fd, "100 OK");
                }
            } else if(strcmp(line, "KICK") == 0){
                client_list *target = find_by_nickname(args);
                if(me->nickname[0] == '\0' || me != room_op){
                    send_line(fd, "203 DENIED");
                } else if(args[0] == '\0' || target == me){
                    send_line(fd, "999 UNKNOWN ERROR");
                } else if(target == NULL){
                    send_line(fd, "202 UNKNOWN NICKNAME");
                } else {
                    snprintf(out, sizeof(out), "KICK %s %s", target->nickname, me->nickname);
                    broadcast(me, out);
                    leave_room(target);
                    send_line(fd, "100 OK");
                }
            } else if(strcmp(line, "TOPIC") == 0){
                if(me->nickname[0] == '\0' || me != room_op){
                    send_line(fd, "203 DENIED");
                } else if(args[0] == '\0'){
                    send_line(fd, "999 UNKNOWN ERROR");
                } else {
                    snprintf(room_topic, sizeof(room_topic), "%s", args);
                    strcpy(room_topic_by, me->nickname);
                    snprintf(out, sizeof(out), "TOPIC %s %s", room_topic_by, room_topic);
                    broadcast(me, out);
                    send_line(fd, "100 OK");
                }
            } else if(strcmp(line, "QUIT") == 0){
                send_line(fd, "100 OK");
                if(me->nickname[0] != '\0'){
                    snprintf(out, sizeof(out), "QUIT %s", me->nickname);
                    broadcast(me, out);
                    leave_room(me);
                }
                quit = 1;
            } else {
                send_line(fd, "999 UNKNOWN ERROR");
            }

            pthread_mutex_unlock(&lock);
            line = end + 1;
        }

        int rest = len - (line - buffer);
        for(int i = 0; i < rest; i++){
            buffer[i] = line[i];
        }
        len = rest;

        if(len == sizeof(buffer) - 1){
            pthread_mutex_lock(&lock);
            send_line(fd, "999 UNKNOWN ERROR");
            pthread_mutex_unlock(&lock);
            len = 0;
        }
    }

    pthread_mutex_lock(&lock);
    if(me->nickname[0] != '\0'){
        snprintf(out, sizeof(out), "QUIT %s", me->nickname);
        broadcast(me, out);
        leave_room(me);
    }
    printf("[%d] disconnected\n", fd);
    remove_client(me);
    pthread_mutex_unlock(&lock);

    close(fd);
    return NULL;
}

int main(){
    signal(SIGPIPE, SIG_IGN);

    int server_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    int yes = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = INADDR_ANY;
    if(bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0){
        perror("bind");
        return 1;
    }
    listen(server_socket, 5);

    while(1){
        int client_socket = accept(server_socket, NULL, NULL);
        if(client_socket < 0) continue;

        client_list *new_client = (client_list *)malloc(sizeof(client_list));
        new_client->client = client_socket;
        new_client->nickname[0] = '\0';
        new_client->next = NULL;

        pthread_mutex_lock(&lock);
        if(client_head == NULL){
            client_head = new_client;
        } else {
            client_list *tail = client_head;
            while(tail->next != NULL) tail = tail->next;
            tail->next = new_client;
        }
        printf("[%d] connected\n", client_socket);
        pthread_mutex_unlock(&lock);

        pthread_t thread;
        pthread_create(&thread, NULL, handle_client, new_client);
        pthread_detach(thread);
    }
    return 0;
}
