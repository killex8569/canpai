#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include "protocol.h"

#define DEFAULT_HOST "127.0.0.1"
#define DEFAULT_PORT 12345

int send_all(int sock, void *buffer, size_t length) { 
    char *ptr = (char *)buffer; // On caste le buffer en char --> Octets par octets
    while (length > 0) { // Tant qu'il reste des données à lire
        size_t sent = send(sock, ptr, length, 0); // Envoie `lenght` d'octet depuis le buffer vers le socket
        if (sent <= 0) { // Gestion d'erreur
            return -1;
        }
        ptr += sent; // On avance
        length -= (size_t)sent; // Décrémente la valeur d'octet à envoyer
    }
    return 0;
}


int recv_all(int sock, void *buffer, size_t length) { 
    char *ptr = (char *)buffer; // On caste le buffer en char puis on le place dans ptr
    while (length > 0) { // Tant qu'il reste des élément on continue
        size_t recvd = recv(sock, ptr, length, 0);
        if (recvd <= 0) { // Gestion d'erreur
            return -1;
        }
        ptr += recvd;
        length -= (size_t)recvd;
    }
    return 0;
}



int connect_to_server(char *host, int port) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    if (inet_pton(AF_INET, host, &addr.sin_addr) <= 0) {
        fprintf(stderr, "Adresse IP invalide: %s\n", host);
        close(sock);
        exit(EXIT_FAILURE);
    }

    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect");
        close(sock);
        exit(EXIT_FAILURE);
    }

    return sock;
}

int main() {
    return 0;
}