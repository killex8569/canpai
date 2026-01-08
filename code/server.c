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

int send_maj(int sock, int remaining, int lastMove) {
    MajMsg msg = { .id = htonl(MSG_MAJ),
                   .remaining = htonl(remaining),
                   .lastMove = htonl(lastMove) };
    build_plateau(msg.plateau, remaining);
    return send_all(sock, &msg, sizeof(msg));
}

int send_finish(int sock, const char *winner) {
    FinishMsg msg = { .id = htonl(MSG_FINISH) };
    snprintf(msg.vainqueur, WINNER_LEN, "%s", winner);
    return send_all(sock, &msg, sizeof(msg));
}

int send_deco(int sock) {
    DecoMsg msg = { .id = htonl(MSG_DECO) };
    return send_all(sock, &msg, sizeof(msg));
}

void build_plateau(char *dst, int remaining) {
    // fill the tab passed as argument
    int bars = remaining;
    if (bars > PLATEAU_LEN - 1) {
        bars = PLATEAU_LEN - 1;
    }
    for (int i = 0; i < bars; i++) {
        dst[i] = '|';
    }
    dst[bars] = '\0';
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


int expect_id(int sock, int expected) { // permet de vérifier si l'id du message est celui attendu
    int netId = 0; // création d'une variable netId qui initialise à 0
    if (recv_all(sock, &netId, sizeof(netId)) < 0) { // appelle la fonction recv_all pour recevoir des données depuis la socket
        return -1; // si la lecture échoue (connexion fermée ou erreur réseau) on retourne -1
    }
    int id = ntohl(netId); // convertit l'entier du format réseau (big-endian) vers le format machine (little-endian)
    return (id == expected) ? 0 : -1; // retourne 0 si l'id est celui attendu, sinon retourne -1
}



int main(int argc, char **argv) {
    
    return 0;
}
