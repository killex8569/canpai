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

#define DEFAULT_PORT 12345
#define MAX_CLIENTS 2
#define STARTING_STICKS 21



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



int create_server_socket(int port) { 
    int srv = socket(AF_INET, SOCK_STREAM, 0); // création d'un socket TCP avec l'adresse IP et le port 
    
    if (srv < 0) { // afin de retourner une erreur lors de la création si nécessaire 
        perror("socket"); /// message d’erreur système
        exit(EXIT_FAILURE); 
    }

    int opt = 1; // créer une variable entière opt et lui donne la valeur 1
    if (setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) { // Autoriser la réutilisation rapide d’une adresse/port TCP, 
    //sert à configurer des options sur une socket, 
    // autorise la réutilisation de l’adresse et du port
        perror("setsockopt"); 
        close(srv); // Ferme le socket pour éviter une fuite
        exit(EXIT_FAILURE); // Termine immédiatement le programme avec un code d’erreur
    }

    struct sockaddr_in addr; // structure contenant l’adresse du serveur (IP + port)
    memset(&addr, 0, sizeof(addr)); // Initialise la structure à 0 
    addr.sin_family = AF_INET; // ipv4
    addr.sin_addr.s_addr = htonl(INADDR_ANY); // htons → conversion du port vers le format réseau
    addr.sin_port = htons(port);

    if (bind(srv, (struct sockaddr *)&addr, sizeof(addr)) < 0) { // associe la socket à l’adresse IP et au port
        perror("bind"); // erreur si le port est déja utilisé
        close(srv);
        exit(EXIT_FAILURE);
    }

    if (listen(srv, MAX_CLIENTS) < 0) { // met la socket en écoute
        perror("listen");
        close(srv);
        exit(EXIT_FAILURE);
    }

    return srv; // retourne le descripteur de la socket serveur prête à accepter des connexions
}


int accept_client(int serverSock, int player) { // attente de connexion de la part d'un client
    
    struct sockaddr_in cliAddr; // contenu les infos du client : ip et ports

    socklen_t cliLen = sizeof(cliAddr); // / taille de la structure 

    int cli = accept(serverSock, (struct sockaddr *)&cliAddr, &cliLen); // attente de la connexion d'un client, une fois accepté, création d'une nouvelle socket pour le client
    
    if (cli < 0) { // verification de la connexion, si elle a échouée
        perror("accept");
        return -1;
    }

    printf("Client %d connecté.\n", player);

    if (expect_id(cli, MSG_HELLO) < 0) { // verifie que le premier message que le client envoie soit bien un MSG_HELLO // respect du protocole
        printf("Client %d a envoyé un mauvais message initial.\n", player);
        close(cli);
        return -1;
    }

    if (send_welcome(cli, player) < 0) { // envoie de message de bienvenue au client qui échoue
        printf("Impossible d'envoyer Welcome au client %d.\n", player);
        close(cli);
        return -1;
    }

    return cli; // retourne la socket du client
}

int handle_give_up(int sock) { 
    (void)sock; // ignore le paramètre sock
    return 0;
}


void close_pair(int c1, int c2) {
    
    if (c1 >= 0) close(c1); // vérifie que la première socket est valide, si oui ferme socket pour libéere des ressources systèmes
    
    if (c2 >= 0) close(c2); // vérifie la meme chose pour l'autre client
}


int main(int argc, char **argv) {
    int port = DEFAULT_PORT;

    // définition du port via le CLI
    if (argc >= 2) {
        port = atoi(argv[1]);
    }

    int serverSock = create_server_socket(port);
    printf("Serveur Nim lancé sur le port %u.\n", port);

    int clients[2] = {-1, -1};
    char names[2][NAME_LEN] = {"J1", "J2"};

    // client 1
    clients[0] = accept_client(serverSock, 1);
    if (clients[0] < 0) {
        close(serverSock);
        return 1;
    }

    // stand by client 1
    if (send_standby(clients[0]) < 0) {
        printf("Impossible d'envoyer Stand_by.\n");
        close_pair(clients[0], -1);
        close(serverSock);
        return 1;
    }

    // client 2
    clients[1] = accept_client(serverSock, 2);
    if (clients[1] < 0) {
        close_pair(clients[0], clients[1]);
        close(serverSock);
        return 1;
    }

    // imposer les noms de joueurs via le CLI
    if (argc >= 3) {
        snprintf(names[0], NAME_LEN, "%s", argv[2]);
    }
    if (argc >= 4) {
        snprintf(names[1], NAME_LEN, "%s", argv[3]);
    }

    // lancement du jeu
    for (int i = 0; i < 2; i++) {
        if (send_begin(clients[i], names[i]) < 0) {
            printf("Impossible d'envoyer Begin au client %d.\n", i + 1);
            close_pair(clients[0], clients[1]);
            close(serverSock);
            return 1;
        }
    }

    int sticks = STARTING_STICKS;
    int current = 0;
    int lastMove = 0;
    printf("La partie commence avec %d bâtonnets.\n", sticks);

    while (1) {
        if (send_give_tour(clients[current]) < 0) {
            printf("Perte du client %d.\n", current + 1);
            break;
        }

        int netId = 0;
        if (recv_all(clients[current], &netId, sizeof(netId)) < 0) {
            printf("Client %d déconnecté.\n", current + 1);
            break;
        }
        int id = ntohl(netId);

        if (id == MSG_GIVE_UP) {
            handle_give_up(clients[current]);
            int winner = 1 - current;
            for (int i = 0; i < 2; i++) {
                send_finish(clients[i], names[winner]);
                send_deco(clients[i]);
            }
            close_pair(clients[0], clients[1]);
            close(serverSock);
            return EXIT_SUCCESS;
        } else if (id != MSG_MOVE) {
            printf("Message inattendu (%d) du client %d.\n", id, current + 1);
            break;
        }

        int move = 0;
        if (read_move(clients[current], &move) < 0) {
            printf("Impossible de lire le mouvement du client %d.\n", current + 1);
            break;
        }

        if (move < 1 || move > 3 || move > sticks) {
            printf("Mouvement invalide (%d) du client %d.\n", move, current + 1);
            continue;
        }

        sticks -= move;
        lastMove = move;
        printf("Client %d prend %d bâtonnets, reste %d.\n", current + 1, move, sticks);

        for (int i = 0; i < 2; i++) {
            if (send_maj(clients[i], sticks, lastMove) < 0) {
                printf("Impossible d'envoyer MAJ au client %d.\n", i + 1);
                close_pair(clients[0], clients[1]);
                close(serverSock);
                return EXIT_FAILURE;
            }
        }

        if (sticks <= 0) {
            int winner = 1 - current;
            for (int i = 0; i < 2; i++) {
                send_finish(clients[i], names[winner]);
                send_deco(clients[i]);
            }
            break;
        }

        current = 1 - current;
    }

    close_pair(clients[0], clients[1]);
    close(serverSock);
    return EXIT_SUCCESS;
}

