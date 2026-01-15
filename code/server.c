#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <time.h>

#include "protocol.h"

#define DEFAULT_PORT 12345
#define MAX_CLIENTS 2
#define STARTING_STICKS 21

/**
 * @brief Envoie un message de bienvenue à un client connecté.
 *
 * Cette fonction construit un message de type `WelcomeMsg` contenant l'identifiant du joueur,
 * puis l'envoie via la socket spécifiée.
 *
 * @param sock Descripteur de socket connecté au client.
 * @param player Numéro du joueur (1 ou 2).
 * @return int Nombre d'octets envoyés, ou -1 en cas d'erreur.
 */
int send_welcome(int sock, int player) {
    // htonl permet d'etre sur d'envoyer les données en big-endian 
    // le standard Network Byte Order impose le big-endian pour la communication
    WelcomeMsg msg = { .id = htonl(MSG_WELCOME), .player = htonl(player) };
    return send(sock, &msg, sizeof(WelcomeMsg), 0);
}

/**
 * @brief Envoie un message de mise en attente à un client.
 *
 * Cette fonction envoie un message de type `StandByMsg` pour indiquer au client
 * qu'il doit attendre un autre joueur.
 *
 * @param sock Descripteur de socket connecté au client.
 * @return int Nombre d'octets envoyés, ou -1 en cas d'erreur.
 */
int send_standby(int sock) {
    StandByMsg msg = { .id = htonl(MSG_STAND_BY) };
    return send(sock, &msg, sizeof(StandByMsg), 0);
}

/**
 * @brief Envoie un message de début de partie à un client.
 *
 * Cette fonction envoie un message de type `BeginMsg` contenant le nom du joueur,
 * pour indiquer le début de la partie.
 *
 * @param sock Descripteur de socket connecté au client.
 * @param name Nom du joueur.
 * @return int Nombre d'octets envoyés, ou -1 en cas d'erreur.
 */
int send_begin(int sock, const char *name) {
    BeginMsg msg = { .id = htonl(MSG_BEGIN) };
    snprintf(msg.nomJoueur, NAME_LEN, "%s", name);
    return send(sock, &msg, sizeof(BeginMsg), 0);
}

/**
 * @brief Envoie un message indiquant que c'est au tour du joueur.
 *
 * Cette fonction envoie un message de type `GiveTourMsg` pour informer le client
 * que c'est son tour de jouer.
 *
 * @param sock Descripteur de socket connecté au client.
 * @return int Nombre d'octets envoyés, ou -1 en cas d'erreur.
 */
int send_give_tour(int sock) {
    GiveTourMsg msg = { .id = htonl(MSG_GIVE_TOUR) };
    return send(sock, &msg, sizeof(GiveTourMsg), 0);
}

/**
 * @brief Construit une représentation textuelle du plateau de jeu.
 *
 * Cette fonction remplit un tableau de caractères avec des '|' pour représenter
 * les bâtonnets restants.
 *
 * @param dst Tableau de caractères où stocker le plateau.
 * @param remaining Nombre de bâtonnets restants.
 */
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

/**
 * @brief Envoie une mise à jour de l'état du jeu aux clients.
 *
 * Cette fonction envoie un message de type `MajMsg` contenant le nombre de bâtonnets restants,
 * le dernier mouvement effectué, et une représentation textuelle du plateau.
 *
 * @param sock Descripteur de socket connecté au client.
 * @param remaining Nombre de bâtonnets restants.
 * @param lastMove Dernier mouvement effectué.
 * @return int Nombre d'octets envoyés, ou -1 en cas d'erreur.
 */
int send_maj(int sock, int remaining, int lastMove) {
    MajMsg msg = { .id = htonl(MSG_MAJ),
                   .remaining = htonl(remaining),
                   .lastMove = htonl(lastMove) };
    build_plateau(msg.plateau, remaining);
    return send(sock, &msg, sizeof(MajMsg), 0);
}

/**
 * @brief Envoie un message de fin de partie aux clients.
 *
 * Cette fonction envoie un message de type `FinishMsg` contenant le nom du gagnant.
 *
 * @param sock Descripteur de socket connecté au client.
 * @param winner Nom du gagnant.
 * @return int Nombre d'octets envoyés, ou -1 en cas d'erreur.
 */
int send_finish(int sock, const char *winner) {
    FinishMsg msg = { .id = htonl(MSG_FINISH) };
    snprintf(msg.vainqueur, WINNER_LEN, "%s", winner);
    return send(sock, &msg, sizeof(FinishMsg), 0);
}

/**
 * @brief Envoie un message de déconnexion aux clients.
 *
 * Cette fonction envoie un message de type `DecoMsg` pour indiquer la fin de la connexion.
 *
 * @param sock Descripteur de socket connecté au client.
 * @return int Nombre d'octets envoyés, ou -1 en cas d'erreur.
 */
int send_deco(int sock) {
    DecoMsg msg = { .id = htonl(MSG_DECO) };
    return send(sock, &msg, sizeof(DecoMsg), 0);
}

/**
 * @brief Lit un mouvement envoyé par un client.
 *
 * Cette fonction lit un message de type `MoveMsg` depuis la socket et extrait le mouvement.
 *
 * @param sock Descripteur de socket connecté au client.
 * @param move Pointeur vers un entier où stocker le mouvement.
 * @return int 0 en cas de succès, -1 en cas d'erreur.
 */
int read_move(int sock, int *move) { // permet de ire un message réseau MoveMsg
    MoveMsg msg = {0}; // création d'une variable MoveMsg qui initialise toute la structure à 0

    size_t recvd = recv(sock, (char *)&msg + sizeof(int), sizeof(MoveMsg) - sizeof(int), 0);
    if (recvd <= 0) { // Gestion d'erreur
        return -1;
    }
    
    *move = ntohl(msg.move); // Récupère le champ move depuis la structure msg 
    // convertit l’entier du format réseau (big-endian)
    // Vers le format machine (little-endian) 
    // stocke la valeur convertie à l’adresse pointée par move
    return 0;
}

/**
 * @brief Vérifie si l'identifiant du message reçu correspond à celui attendu.
 *
 * Cette fonction lit un identifiant de message depuis la socket et vérifie s'il correspond
 * à l'identifiant attendu.
 *
 * @param sock Descripteur de socket connecté au client.
 * @param expected Identifiant de message attendu.
 * @return int 0 si l'identifiant correspond, -1 sinon ou en cas d'erreur.
 */
int expect_id(int sock, int expected) { // permet de vérifier si l'id du message est celui attendu
    int netId = 0; // création d'une variable netId qui initialise à 0
    size_t recvd = recv(sock, &netId, sizeof(int), 0);
    if (recvd <= 0) { // Gestion d'erreur
        return -1;
    }
    int id = ntohl(netId); // convertit l'entier du format réseau (big-endian) vers le format machine (little-endian)
    return (id == expected) ? 0 : -1; // retourne 0 si l'id est celui attendu, sinon retourne -1
}


/**
 * @brief Crée une socket serveur et la configure pour écouter les connexions entrantes.
 *
 * Cette fonction crée une socket TCP, la configure pour réutiliser l'adresse et le port,
 * puis l'associe à l'adresse et au port spécifiés.
 *
 * @param port Port sur lequel le serveur doit écouter.
 * @return int Descripteur de socket en cas de succès, ou quitte le programme en cas d'erreur.
 */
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

/**
 * @brief Accepte une connexion entrante d'un client.
 *
 * Cette fonction attend une connexion client, vérifie que le premier message reçu
 * est un `MSG_HELLO`, puis envoie un message de bienvenue.
 *
 * @param serverSock Descripteur de socket du serveur.
 * @param player Numéro du joueur (1 ou 2).
 * @return int Descripteur de socket du client en cas de succès, -1 en cas d'erreur.
 */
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

/**
 * @brief Gère un abandon de la part d'un joueur.
 *
 * Cette fonction est appelée lorsqu'un joueur abandonne la partie.
 * Elle est actuellement un stub et ne fait rien.
 *
 * @param sock Descripteur de socket connecté au client.
 * @return int Toujours 0.
 */
int handle_give_up(int sock) { 
    (void)sock; // ignore le paramètre sock
    return 0;
}

/**
 * @brief Ferme deux sockets de clients.
 *
 * Cette fonction ferme les sockets des deux clients si elles sont valides.
 *
 * @param c1 Descripteur de socket du premier client.
 * @param c2 Descripteur de socket du deuxième client.
 */
void close_pair(int c1, int c2) {
    
    if (c1 >= 0) close(c1); // vérifie que la première socket est valide, si oui ferme socket pour libéere des ressources systèmes
    
    if (c2 >= 0) close(c2); // vérifie la meme chose pour l'autre client
}

/**
 * @brief Point d'entrée du serveur du jeu de Nim.
 *
 * Cette fonction initialise le serveur, accepte les connexions des clients,
 * et gère le déroulement de la partie.
 *
 * @param argc Nombre d'arguments en ligne de commande.
 * @param argv Tableau des arguments en ligne de commande.
 * @return int Code de retour du programme.
 */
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

    srand(time(NULL));
    int sticks = STARTING_STICKS;
    int current = rand() % 2;
    int lastMove = 0;
    printf("La partie commence avec %d bâtonnets.\n", sticks);

    while (1) {
        if (send_give_tour(clients[current]) < 0) {
            printf("Perte du client %d.\n", current + 1);
            break;
        }

        int netId = 0;
        size_t recvd = recv(clients[current], &netId, sizeof(int), 0);
        if (recvd <= 0) { // Gestion d'erreur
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

