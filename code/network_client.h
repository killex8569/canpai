#ifndef NETWORK_H
#define NETWORK_H

#include "game_state.h"
#include "protocol.h"

// Fonctions de connexion
int network_connect_to_server(const char *host, int port);
int network_send_hello(int sock);

// Envoi de messages
int network_send_move(int sock, int move);
int network_send_give_up(int sock);

// Thread réseau
gpointer network_thread_func(gpointer data);

// Fonctions utilitaires (send_all, recv_all)
int send_all(int sock, void *buffer, size_t length);
int recv_all(int sock, void *buffer, size_t length);

#endif