/*******************************************************************************
 * @file    multithread_time_server.c
 * @brief   Time Server su dung multithread
 * @date
 *******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>

void *client_thread(void *);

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

    printf("Time Server is listening on port 8080...\n");

    while (1) {

        int client = accept(listener,
                            NULL,
                            NULL);

        if (client < 0) {
            perror("accept() failed");
            continue;
        }

        printf("New client connected: %d\n",
               client);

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

        int len = recv(client,
                       buf,
                       sizeof(buf) - 1,
                       0);

        if (len <= 0)
            break;

        buf[len] = 0;

        printf("Received from %d: %s",
               client,
               buf);

        // =========================
        // LAY THOI GIAN HE THONG
        // =========================

        time_t now = time(NULL);

        struct tm *t = localtime(&now);

        char time_str[128];

        strftime(time_str,
                 sizeof(time_str),
                 "Current time: %Y-%m-%d %H:%M:%S\n",
                 t);

        send(client,
             time_str,
             strlen(time_str),
             0);
    }

    printf("Client %d disconnected\n",
           client);

    close(client);

    return NULL;
}