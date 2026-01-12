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

int network_send_hello(int sock) {
    HelloMsg msg = { .id = htonl(MSG_HELLO) };
    return send(sock, &msg, sizeof(HelloMsg), 0);
}

int network_send_move(int sock, int move) {
    MoveMsg msg = { .id = htonl(MSG_MOVE), .move = htonl(move) };
    return send(sock, &msg, sizeof(MoveMsg), 0);
}

int network_send_give_up(int sock) {
    GiveUpMsg msg = { .id = htonl(MSG_GIVE_UP) };
    return send(sock, &msg, sizeof(GiveUpMsg), 0);
}

// Structure pour passer des données au thread principal GTK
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

// Callbacks GTK appelés depuis le thread principal
static gboolean on_network_welcome(gpointer user_data) {
    NetworkEvent *event = (NetworkEvent *)user_data;
    ui_handle_welcome(event->state, event->data.welcome.player);
    g_free(event);
    return G_SOURCE_REMOVE;
}

static gboolean on_network_standby(gpointer user_data) {
    NetworkEvent *event = (NetworkEvent *)user_data;
    ui_handle_standby(event->state);
    g_free(event);
    return G_SOURCE_REMOVE;
}

static gboolean on_network_begin(gpointer user_data) {
    NetworkEvent *event = (NetworkEvent *)user_data;
    ui_handle_begin(event->state, event->data.begin.name);
    g_free(event);
    return G_SOURCE_REMOVE;
}

static gboolean on_network_give_tour(gpointer user_data) {
    NetworkEvent *event = (NetworkEvent *)user_data;
    ui_handle_give_tour(event->state);
    g_free(event);
    return G_SOURCE_REMOVE;
}

static gboolean on_network_maj(gpointer user_data) {
    NetworkEvent *event = (NetworkEvent *)user_data;
    ui_handle_maj(event->state, event->data.maj.remaining, 
                  event->data.maj.last_move, event->data.maj.plateau);
    g_free(event);
    return G_SOURCE_REMOVE;
}

static gboolean on_network_finish(gpointer user_data) {
    NetworkEvent *event = (NetworkEvent *)user_data;
    ui_handle_finish(event->state, event->data.finish.winner);
    g_free(event);
    return G_SOURCE_REMOVE;
}

static gboolean on_network_deco(gpointer user_data) {
    NetworkEvent *event = (NetworkEvent *)user_data;
    ui_handle_deco(event->state);
    g_free(event);
    return G_SOURCE_REMOVE;
}

static gboolean on_network_error(gpointer user_data) {
    NetworkEvent *event = (NetworkEvent *)user_data;
    ui_handle_error(event->state, "Connexion perdue");
    g_free(event);
    return G_SOURCE_REMOVE;
}

// Thread réseau qui écoute les messages du serveur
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