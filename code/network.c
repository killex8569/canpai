#include "network.h"
#include "ui_callbacks.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

/**
 * @brief Établit une connexion TCP avec un serveur donné.
 *
 * Cette fonction crée une socket, configure l'adresse du serveur et tente de se connecter.
 * Elle retourne le descripteur de socket en cas de succès, ou -1 en cas d'échec.
 *
 * @param host Adresse IP ou nom d'hôte du serveur.
 * @param port Port du serveur.
 * @return int Descripteur de socket en cas de succès, -1 en cas d'échec.
 */
int network_connect_to_server(const char *host, int port) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        return -1;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    if (inet_pton(AF_INET, host, &addr.sin_addr) <= 0) {
        close(sock);
        return -1;
    }

    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(sock);
        return -1;
    }

    return sock;
}

/**
 * @brief Envoie un message "HELLO" au serveur pour initier la communication.
 *
 * Cette fonction construit un message de type `HelloMsg` et l'envoie via la socket.
 *
 * @param sock Descripteur de socket connecté au serveur.
 * @return int Nombre d'octets envoyés, ou -1 en cas d'erreur.
 */
int network_send_hello(int sock) {
    HelloMsg msg = { .id = htonl(MSG_HELLO) };
    return send(sock, &msg, sizeof(HelloMsg), 0);
}

/**
 * @brief Envoie un mouvement au serveur.
 *
 * Cette fonction construit un message de type `MoveMsg` contenant le mouvement
 * (nombre de bâtonnets pris) et l'envoie via la socket.
 *
 * @param sock Descripteur de socket connecté au serveur.
 * @param move Nombre de bâtonnets pris (mouvement).
 * @return int Nombre d'octets envoyés, ou -1 en cas d'erreur.
 */
int network_send_move(int sock, int move) {
    MoveMsg msg = { .id = htonl(MSG_MOVE), .move = htonl(move) };
    return send(sock, &msg, sizeof(MoveMsg), 0);
}


/**
 * @brief Envoie un message d'abandon au serveur.
 *
 * Cette fonction construit un message de type `GiveUpMsg` et l'envoie via la socket.
 *
 * @param sock Descripteur de socket connecté au serveur.
 * @return int Nombre d'octets envoyés, ou -1 en cas d'erreur.
 */
int network_send_give_up(int sock) {
    GiveUpMsg msg = { .id = htonl(MSG_GIVE_UP) };
    return send(sock, &msg, sizeof(GiveUpMsg), 0);
}

/**
 * @brief Structure pour encapsuler les événements réseau à traiter par le thread GTK.
 *
 * Cette structure permet de passer des données entre le thread réseau et le thread principal GTK.
 * Elle contient un identifiant de message et une union pour stocker les données spécifiques à chaque type de message.
 */
typedef struct {
    AppState *state;
    int msg_id;
    union {
        struct {
            int player;
        } welcome;
        struct {
            char name[8];
        } begin;
        struct {
            int remaining;
            int last_move;
            char plateau[13];
        } maj;
        struct {
            char winner[25];
        } finish;
    } data;
} NetworkEvent;

/**
 * @brief Callback GTK pour traiter un message de bienvenue.
 *
 * Cette fonction est appelée par le thread principal GTK pour traiter un message de bienvenue.
 * Elle met à jour l'interface utilisateur en conséquence.
 *
 * @param user_data Pointeur vers une structure `NetworkEvent`.
 * @return gboolean `G_SOURCE_REMOVE` pour indiquer que la source ne doit pas être rappelée.
 */
static gboolean on_network_welcome(gpointer user_data) {
    NetworkEvent *event = (NetworkEvent *)user_data;
    ui_handle_welcome(event->state, event->data.welcome.player);
    g_free(event);
    return G_SOURCE_REMOVE;
}

/**
 * @brief Callback GTK pour traiter un message de mise en attente.
 *
 * Cette fonction est appelée par le thread principal GTK pour traiter un message de mise en attente.
 * Elle met à jour l'interface utilisateur en conséquence.
 *
 * @param user_data Pointeur vers une structure `NetworkEvent`.
 * @return gboolean `G_SOURCE_REMOVE` pour indiquer que la source ne doit pas être rappelée.
 */
static gboolean on_network_standby(gpointer user_data) {
    NetworkEvent *event = (NetworkEvent *)user_data;
    ui_handle_standby(event->state);
    g_free(event);
    return G_SOURCE_REMOVE;
}

/**
 * @brief Callback GTK pour traiter un message de début de partie.
 *
 * Cette fonction est appelée par le thread principal GTK pour traiter un message de début de partie.
 * Elle met à jour l'interface utilisateur en conséquence.
 *
 * @param user_data Pointeur vers une structure `NetworkEvent`.
 * @return gboolean `G_SOURCE_REMOVE` pour indiquer que la source ne doit pas être rappelée.
 */
static gboolean on_network_begin(gpointer user_data) {
    NetworkEvent *event = (NetworkEvent *)user_data;
    ui_handle_begin(event->state, event->data.begin.name);
    g_free(event);
    return G_SOURCE_REMOVE;
}


/**
 * @brief Callback GTK pour traiter un message de tour de jeu.
 *
 * Cette fonction est appelée par le thread principal GTK pour traiter un message indiquant que c'est au tour du joueur.
 * Elle met à jour l'interface utilisateur en conséquence.
 *
 * @param user_data Pointeur vers une structure `NetworkEvent`.
 * @return gboolean `G_SOURCE_REMOVE` pour indiquer que la source ne doit pas être rappelée.
 */
static gboolean on_network_give_tour(gpointer user_data) {
    NetworkEvent *event = (NetworkEvent *)user_data;
    ui_handle_give_tour(event->state);
    g_free(event);
    return G_SOURCE_REMOVE;
}


/**
 * @brief Callback GTK pour traiter un message de mise à jour du jeu.
 *
 * Cette fonction est appelée par le thread principal GTK pour traiter un message de mise à jour du jeu.
 * Elle met à jour l'interface utilisateur avec le nombre de bâtonnets restants, le dernier mouvement et l'état du plateau.
 *
 * @param user_data Pointeur vers une structure `NetworkEvent`.
 * @return gboolean `G_SOURCE_REMOVE` pour indiquer que la source ne doit pas être rappelée.
 */
static gboolean on_network_maj(gpointer user_data) {
    NetworkEvent *event = (NetworkEvent *)user_data;
    ui_handle_maj(event->state, event->data.maj.remaining, 
                  event->data.maj.last_move, event->data.maj.plateau);
    g_free(event);
    return G_SOURCE_REMOVE;
}


/**
 * @brief Callback GTK pour traiter un message de fin de partie.
 *
 * Cette fonction est appelée par le thread principal GTK pour traiter un message de fin de partie.
 * Elle met à jour l'interface utilisateur avec le nom du gagnant.
 *
 * @param user_data Pointeur vers une structure `NetworkEvent`.
 * @return gboolean `G_SOURCE_REMOVE` pour indiquer que la source ne doit pas être rappelée.
 */
static gboolean on_network_finish(gpointer user_data) {
    NetworkEvent *event = (NetworkEvent *)user_data;
    ui_handle_finish(event->state, event->data.finish.winner);
    g_free(event);
    return G_SOURCE_REMOVE;
}

/**
 * @brief Callback GTK pour traiter un message de déconnexion.
 *
 * Cette fonction est appelée par le thread principal GTK pour traiter un message de déconnexion.
 * Elle met à jour l'interface utilisateur en conséquence.
 *
 * @param user_data Pointeur vers une structure `NetworkEvent`.
 * @return gboolean `G_SOURCE_REMOVE` pour indiquer que la source ne doit pas être rappelée.
 */
static gboolean on_network_deco(gpointer user_data) {
    NetworkEvent *event = (NetworkEvent *)user_data;
    ui_handle_deco(event->state);
    g_free(event);
    return G_SOURCE_REMOVE;
}

/**
 * @brief Callback GTK pour traiter une erreur réseau.
 *
 * Cette fonction est appelée par le thread principal GTK pour traiter une erreur réseau.
 * Elle affiche un message d'erreur dans l'interface utilisateur.
 *
 * @param user_data Pointeur vers une structure `NetworkEvent`.
 * @return gboolean `G_SOURCE_REMOVE` pour indiquer que la source ne doit pas être rappelée.
 */
static gboolean on_network_error(gpointer user_data) {
    NetworkEvent *event = (NetworkEvent *)user_data;
    ui_handle_error(event->state, "Connexion perdue");
    g_free(event);
    return G_SOURCE_REMOVE;
}

/**
 * @brief Fonction du thread réseau qui écoute les messages du serveur.
 *
 * Cette fonction est exécutée dans un thread séparé et écoute en continu les messages envoyés par le serveur.
 * Elle traite chaque message reçu et planifie les callbacks GTK correspondants pour mettre à jour l'interface utilisateur.
 *
 * @param data Pointeur vers l'état de l'application (`AppState`).
 * @return gpointer Toujours `NULL`.
 */
gpointer network_thread_func(gpointer data) {
    AppState *state = (AppState *)data;
    
    while (1) {
        g_mutex_lock(&state->mutex);
        gboolean should_stop = state->should_stop;
        int sock = state->sock;
        g_mutex_unlock(&state->mutex);
        
        if (should_stop || sock < 0) {
            break;
        }
        
        int netId = 0;
        size_t recvd = recv(sock, &netId, sizeof(int), 0);
        if (recvd <= 0) { // Gestion d'erreur
            NetworkEvent *event = g_new0(NetworkEvent, 1);
            event->state = state;
            g_idle_add(on_network_error, event);
            break;
        }
        
        int id = ntohl(netId);
        NetworkEvent *event = g_new0(NetworkEvent, 1);
        event->state = state;
        event->msg_id = id;
        
        switch (id) {
            case MSG_WELCOME: {
                WelcomeMsg msg = {0};
                size_t recvd = recv(sock, (char *)&msg + sizeof(int), sizeof(WelcomeMsg) - sizeof(int), 0);
                if (recvd <= 0) { // Gestion d'erreur
                    g_free(event);
                    break;
                }
                event->data.welcome.player = ntohl(msg.player);
                g_idle_add(on_network_welcome, event);
                break;
            }
            
            case MSG_STAND_BY:
                g_idle_add(on_network_standby, event);
                break;
                
            case MSG_BEGIN: {
                BeginMsg msg = {0};
                size_t recvd = recv(sock, (char *)&msg + sizeof(int), sizeof(BeginMsg) - sizeof(int), 0);
                if (recvd <= 0) { // Gestion d'erreur
                    g_free(event);
                    break;
                }
                strncpy(event->data.begin.name, msg.nomJoueur, sizeof(event->data.begin.name));
                g_idle_add(on_network_begin, event);
                break;
            }
            
            case MSG_GIVE_TOUR:
                g_idle_add(on_network_give_tour, event);
                break;
                
            case MSG_MAJ: {
                MajMsg msg = {0};
                size_t recvd = recv(sock, (char *)&msg + sizeof(int), sizeof(MajMsg) - sizeof(int), 0);
                if (recvd <= 0) { // Gestion d'erreur
                    g_free(event);
                    break;
                }
                event->data.maj.remaining = ntohl(msg.remaining);
                event->data.maj.last_move = ntohl(msg.lastMove);
                strncpy(event->data.maj.plateau, msg.plateau, sizeof(event->data.maj.plateau));
                g_idle_add(on_network_maj, event);
                break;
            }
            
            case MSG_FINISH: {
                FinishMsg msg = {0};
                size_t recvd = recv(sock, (char *)&msg + sizeof(int), sizeof(FinishMsg) - sizeof(int), 0);
                if (recvd <= 0) { // Gestion d'erreur
                    g_free(event);
                    break;
                }
                strncpy(event->data.finish.winner, msg.vainqueur, sizeof(event->data.finish.winner));
                g_idle_add(on_network_finish, event);
                break;
            }
            
            case MSG_DECO:
                g_idle_add(on_network_deco, event);
                break;
                
            default:
                g_free(event);
                break;
        }
    }
    
    return NULL;
}