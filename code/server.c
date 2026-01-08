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

int send_all(int sock, void *buffer, size_t length) { // void *buffer permet d'accpeter n'importe quel type de données de n'importe quelle taille
    char *ptr = (char *)buffer;
    // on envoie les éléments un à un
    while (length > 0) {
        size_t sent = send(sock, ptr, length, 0);
        if (sent <= 0) {
            return -1;
        }
        ptr += sent; // on déplace le pointeur de la longueur de l'élément envoyé pour pointé vers le début du prochain élément
        length -= (size_t)sent; // on enlève à la longueur du buffer la longueur de l'élément envoyé
    }
    return 0;
}

int send_welcome(int sock, int player) {
    // htonl permet d'etre sur d'envoyer les données en big-endian 
    // le standard Network Byte Order impose le big-endian pour la communication
    WelcomeMsg msg = { .id = htonl(MSG_WELCOME), .player = htonl(player) };
    return send_all(sock, &msg, sizeof(msg));
}

int send_standby(int sock) {
    StandByMsg msg = { .id = htonl(MSG_STAND_BY) };
    return send_all(sock, &msg, sizeof(msg));
}

int send_begin(int sock, const char *name) {
    BeginMsg msg = { .id = htonl(MSG_BEGIN) };
    snprintf(msg.nomJoueur, NAME_LEN, "%s", name);
    return send_all(sock, &msg, sizeof(msg));
}

int send_give_tour(int sock) {
    GiveTourMsg msg = { .id = htonl(MSG_GIVE_TOUR) };
    return send_all(sock, &msg, sizeof(msg));
}



int main(int argc, char **argv) {
    
    return 0;
}
