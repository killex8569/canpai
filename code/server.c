#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include "protocol.h"

int send_all(int sock, const void *buffer, size_t length) {
    const char *ptr = (const char *)buffer;
    while (length > 0) {
        ssize_t sent = send(sock, ptr, length, 0);
        if (sent <= 0) {
            return -1;
        }
        ptr += sent;
        length -= (size_t)sent;
    }
    return 0;
}

int send_welcome(int sock, int player) {
    WelcomeMsg msg = { .id = htonl(MSG_WELCOME), .player = htonl(player) };
    return send_all(sock, &msg, sizeof(msg));
}

int send_standby(int sock) {
    StandByMsg msg = { .id = htonl(MSG_STAND_BY) };
    return send_all(sock, &msg, sizeof(msg));
}


int main(int argc, char **argv) {
    
    return 0;
}
