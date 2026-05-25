/*
 * @file    multithread_chat_server.c
 * @brief   Yeu cau client dang nhap va chuyen tiep tin nhan
 *           su dung ky thuat multithread.
 * @date    2026-04-07
 *******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#include <pthread.h>
#include <sys/select.h>

#define MAX_CLIENTS FD_SETSIZE

void *client_thread(void *);

int clients[MAX_CLIENTS] = {0};
char *ids[MAX_CLIENTS] = {NULL};

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

int main() {

    int listener = socket(AF_INET,
                          SOCK_STREAM,
                          IPPROTO_TCP);

    if (listener == -1) {
        perror("socket() failed");
        return 1;
    }

    if (setsockopt(listener,
                   SOL_SOCKET,
                   SO_REUSEADDR,
                   &(int){1},
                   sizeof(int))) {

        perror("setsockopt() failed");
        close(listener);
        return 1;
    }

    struct sockaddr_in addr = {0};

    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(8080);

    if (bind(listener,
             (struct sockaddr *)&addr,
             sizeof(addr))) {

        perror("bind() failed");
        close(listener);
        return 1;
    }

    if (listen(listener, 5)) {
        perror("listen() failed");
        close(listener);
        return 1;
    }

    printf("Server is listening on port 8080...\n");

    while (1) {

        int client = accept(listener,
                            NULL,
                            NULL);

        if (client < 0) {
            perror("accept() failed");
            continue;
        }

        printf("New client connected %d\n",
               client);

        pthread_mutex_lock(&mutex);

        clients[client] = client;

        pthread_mutex_unlock(&mutex);

        int *pclient = malloc(sizeof(int));

        *pclient = client;

        pthread_t thread_id;

        pthread_create(&thread_id,
                       NULL,
                       client_thread,
                       pclient);

        pthread_detach(thread_id);
    }

    close(listener);

    return 0;
}

void *client_thread(void *params) {

    int client = *(int *)params;

    free(params);

    char buf[256];

    while (1) {

        int ret = recv(client,
                       buf,
                       sizeof(buf) - 1,
                       0);

        if (ret <= 0)
            break;

        buf[ret] = 0;

        printf("Received from %d: %s",
               client,
               buf);

        // Xu ly dang nhap
        if (ids[client] == NULL) {

            char cmd[32];
            char id[32];
            char tmp[32];

            int n = sscanf(buf,
                           "%s%s%s",
                           cmd,
                           id,
                           tmp);

            if (n != 2) {

                char *msg =
                    "Error. Thua hoac thieu tham so!\n";

                send(client,
                     msg,
                     strlen(msg),
                     0);
            }
            else {

                if (strcmp(cmd,
                           "client_id:") != 0) {

                    char *msg =
                        "Error. Sai cu phap!\n";

                    send(client,
                         msg,
                         strlen(msg),
                         0);
                }
                else {

                    ids[client] =
                        malloc(strlen(id) + 1);

                    strcpy(ids[client], id);

                    char *msg =
                        "OK. Hay nhap tin nhan!\n";

                    send(client,
                         msg,
                         strlen(msg),
                         0);
                }
            }
        }

        // Da dang nhap
        else {

            char target[32];

            int n = sscanf(buf,
                           "%s",
                           target);

            if (n == 0)
                continue;

            // Chat all
            if (strcmp(target, "all") == 0) {

                pthread_mutex_lock(&mutex);

                for (int i = 0;
                     i < MAX_CLIENTS;
                     i++) {

                    if (clients[i] != 0 &&
                        ids[i] != NULL &&
                        i != client) {

                        send(i,
                             ids[client],
                             strlen(ids[client]),
                             0);

                        send(i,
                             ": ",
                             2,
                             0);

                        char *pos =
                            buf +
                            strlen(target) + 1;

                        send(i,
                             pos,
                             strlen(pos),
                             0);
                    }
                }

                pthread_mutex_unlock(&mutex);
            }

            // Chat rieng
            else {

                pthread_mutex_lock(&mutex);

                int found = 0;

                for (int i = 0;
                     i < MAX_CLIENTS;
                     i++) {

                    if (ids[i] != NULL &&
                        strcmp(target,
                               ids[i]) == 0) {

                        send(i,
                             ids[client],
                             strlen(ids[client]),
                             0);

                        send(i,
                             ": ",
                             2,
                             0);

                        char *pos =
                            buf +
                            strlen(target) + 1;

                        send(i,
                             pos,
                             strlen(pos),
                             0);

                        found = 1;

                        break;
                    }
                }

                pthread_mutex_unlock(&mutex);

                if (!found) {

                    char *msg =
                        "User khong ton tai!\n";

                    send(client,
                         msg,
                         strlen(msg),
                         0);
                }
            }
        }
    }

    printf("Client %d disconnected\n",
           client);

    pthread_mutex_lock(&mutex);

    clients[client] = 0;

    free(ids[client]);

    ids[client] = NULL;

    pthread_mutex_unlock(&mutex);

    close(client);

    return NULL;
}