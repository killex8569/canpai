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

int send_all(int sock, const void *buffer, size_t length) {
    const char *ptr = (const char *)buffer; // On caste le buffer en char --> Octets par octets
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



int main() {
    return 0;
}