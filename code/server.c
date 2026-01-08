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




int recv_all(int sock, void *buffer, int length) { // recevoir exactement la longueur de buffer en octets depuis une socket TCP
    char *ptr = (char *)buffer; // transforme buffer en char* pour pouvoir l'utiliser comme un pointeur
    
    while (length > 0) { // Tant qu’il reste des octets à recevoir = on boucle
        int recvd = recv(sock, ptr, length, 0); // recv() lit jusqu’à fin de la longueur de buffer en octets
        if (recvd <= 0) { // si il y a une erreur ou que la connexion se referme on retourne -1
            return -1;
        }
        ptr += recvd; // on avance le pointeur dans le buffer
        length -= (int)recvd; // on diminue le nombre d'octets restant à recevoir
        // le programme continue exactement là où il s’était arrêté
    }
    return 0;
}


int read_move(int sock, int *move) { // permet de ire un message réseau MoveMsg
    MoveMsg msg = {0}; // création d'une variable MoveMsg qui initialise toute la structure à 0
    
    if (recv_all(sock, ((char *)&msg) + sizeof(int), sizeof(MoveMsg) - sizeof(int)) < 0) { // appelle la fonction recv_all pour recevoir des données depuis la socket
        // lecture des données depuis le Socket TCP
        // Cast (cast = conversion de type) de l’adresse de msg en char* 
        // sizeof(MoveMsg) - sizeof(int) indique le nombre d’octets à recevoir (MoveMsg - int)
        // Si recv_all échoue (connexion fermée ou erreur réseau)
        return -1; 
    }
    *move = ntohl(msg.move); // Récupère le champ move depuis la structure msg 
    // convertit l’entier du format réseau (big-endian)
    // Vers le format machine (little-endian) 
    // stocke la valeur convertie à l’adresse pointée par move
    return 0;
}




int main(int argc, char **argv) {
    
    return 0;
}
