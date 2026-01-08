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

// message Bienvenue
// Fonction appelée quand le serveur envoie un message de bienvenue
// "sock" est le socket réseau (la connexion avec le serveur)
void handle_welcome(int sock) {

    // On crée une variable "msg" de type WelcomeMsg
    // {0} signifie que toute la structure est remplie avec des zéros au départ
    WelcomeMsg msg = {0};

    // On lit des données venant du serveur à travers le socket
    if (recv_all(sock, ((char *)&msg) + sizeof(int), sizeof(WelcomeMsg) - sizeof(int)) < 0) {

        // On affiche un message d’erreur sur la sortie d’erreur
        fprintf(stderr, "Perte de connexion en lisant Welcome.\n");

        // On arrête immédiatement le programme avec un code d’erreur
        exit(EXIT_FAILURE);
    }

    // msg.player est un entier reçu depuis le réseau. ntohl convertit cet entier du format réseau vers le format de la machine
    int player = ntohl(msg.player);

    // On affiche le numéro du joueur attribué par le serveur
    printf("Connecté. Vous êtes le joueur %d.\n", player);
}


// attente
void handle_standby(void) {
    printf("En attente d'un second joueur...\n");
}

// Début de partie
void handle_begin(int sock) {
    BeginMsg msg = {0};
    // On lit des données venant du serveur à travers le socket
    if (recv_all(sock, ((char *)&msg) + sizeof(int), sizeof(BeginMsg) - sizeof(int)) < 0) {
        fprintf(stderr, "Perte de connexion en lisant Begin.\n");
        exit(EXIT_FAILURE);
    }
    printf("La partie commence. Votre nom: %s\n", msg.nomJoueur);
}

void handle_maj(int sock) {
    MajMsg msg = {0};
    // On lit des données venant du serveur à travers le socket
    if (recv_all(sock, ((char *)&msg) + sizeof(int), sizeof(MajMsg) - sizeof(int)) < 0) {
        fprintf(stderr, "Perte de connexion en lisant MAJ.\n");
        exit(EXIT_FAILURE);
    }

    int remaining = ntohl(msg.remaining); //  MAN : The ntohl() function converts the unsigned integer netlong from network byte order to host byte order
    int lastMove = ntohl(msg.lastMove);
    printf("[MAJ] Plateau: %s | Dernier coup: %d | Restant: %d\n", msg.plateau, lastMove, remaining);
}




// Message finish
void handle_finish(int sock, int *shouldExit) {
    FinishMsg msg = {0};
    if (recv_all(sock, ((char *)&msg) + sizeof(int32_t), sizeof(FinishMsg) - sizeof(int32_t)) < 0) {
        fprintf(stderr, "Perte de connexion en lisant Finish.\n");
        exit(EXIT_FAILURE);
    }
    printf("Partie terminée. Vainqueur: %s\n", msg.vainqueur);
    *shouldExit = 1;
}

// Déconnexion
void handle_deco(int *shouldExit) {
    printf("Déconnexion par le serveur.\n");
    *shouldExit = 1;
}

// Tour du joueur
void prompt_and_send_move(int sock) {
    char buffer[32];
    printf("Votre tour (1-3) ou q pour abandonner: ");
    fflush(stdout);

    if (!fgets(buffer, sizeof(buffer), stdin)) {
        printf("Lecture impossible, abandon.\n");
        send_give_up(sock);
        return;
    }

    if (buffer[0] == 'q' || buffer[0] == 'Q') {
        send_give_up(sock);
        printf("Vous abandonnez.\n");
        return;
    }

    int move = atoi(buffer);
    if (move < 1 || move > 3) {
        printf("Coup invalide, envoyez entre 1 et 3.\n");
        prompt_and_send_move(sock);
        return;
    }

    if (send_move(sock, move) < 0) {
        fprintf(stderr, "Impossible d'envoyer le coup.\n");
        exit(EXIT_FAILURE);
    }
}




int main(int argc, char **argv) {
    // Utilisation des constantes
    char *host = DEFAULT_HOST;
    int port = DEFAULT_PORT;

    if (argc >= 2) {
        host = argv[1];
    }
    if (argc >= 3) {
        port = (int)atoi(argv[2]);
    }

    int sock = connect_to_server(host, port); // Connexion au serveur
    printf("Connecté à %s:%u\n", host, port); 

    if (send_hello(sock) < 0) { // Gestion d'erreur
        fprintf(stderr, "Impossible d'envoyer Hello.\n");
        close(sock);
        return EXIT_FAILURE;
    }

    int shouldExit = 0;

    while (!shouldExit) { // Tant que pas shouldexit n'est pas égal à 1 (1 = quitter)
        int netId = 0;
        if (recv_all(sock, &netId, sizeof(netId)) < 0) {
            printf("Connexion perdue.\n");
            break;
        }
        int id = ntohl(netId);
        // Déterminer le type de fonction à utiliser pour chaques messages
        switch (id) {
            case MSG_WELCOME:
                handle_welcome(sock);
                break;
            case MSG_STAND_BY:
                handle_standby();
                break;
            case MSG_BEGIN:
                handle_begin(sock);
                break;
            case MSG_GIVE_TOUR:
                printf("C'est votre tour.\n");
                prompt_and_send_move(sock);
                break;
            case MSG_MAJ:
                handle_maj(sock);
                break;
            case MSG_FINISH:
                handle_finish(sock, &shouldExit);
                break;
            case MSG_DECO:
                handle_deco(&shouldExit);
                break;
            default:
                printf("Message inconnu (%d).\n", id);
                shouldExit = 1;
                break;
        }
    }

    close(sock);
    return EXIT_SUCCESS;
}