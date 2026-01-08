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
   
    // Création d’une socket TCP IPv4
    int sock = socket(AF_INET, SOCK_STREAM, 0); // AF_INET  : IPv4, SOCK_STREAM : protocol utilisé ici (TCP)

    // Vérifie que la socket a bien été créée
    if (sock < 0) {
        perror("socket");          // Affiche l’erreur système
        exit(EXIT_FAILURE);        // Arrête le programme en cas d’échec
    }

    // Structure contenant l’adresse du serveur
    struct sockaddr_in addr;

    // Initialise la structure à zéro pour éviter les valeurs indéfinies
    memset(&addr, 0, sizeof(addr));

    // Spécifie que l’on utilise IPv4
    addr.sin_family = AF_INET;

    // Convertit le port en ordre réseau (big-endian)
    addr.sin_port = htons(port);

    // Convertit l’adresse IP (texte) en format binaire
    // inet_pton retourne <= 0 si l’adresse est invalide
    if (inet_pton(AF_INET, host, &addr.sin_addr) <= 0) {
        fprintf(stderr, "Adresse IP invalide: %s\n", host);
        close(sock);               // Ferme la socket avant de quitter
        exit(EXIT_FAILURE);
    }

    // Tente d’établir la connexion TCP avec le serveur
    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect");         // Erreur de connexion
        close(sock);               // Nettoyage
        exit(EXIT_FAILURE);
    }

    // Connexion réussie : retourne le descripteur de socket
    return sock;
}

// envoie message hello
static int send_hello(int sock) {
    HelloMsg msg = { .id = htonl(MSG_HELLO) }; 
    return send_all(sock, &msg, sizeof(msg));
}

// envoie message move
static int send_move(int sock, int move) {
    MoveMsg msg = { .id = htonl(MSG_MOVE), .move = htonl(move) };
    return send_all(sock, &msg, sizeof(msg));
}

// envoie message give up
static int send_give_up(int sock) {
    GiveUpMsg msg = { .id = htonl(MSG_GIVE_UP) };
    return send_all(sock, &msg, sizeof(msg));
}


int main() {
    return 0;
}