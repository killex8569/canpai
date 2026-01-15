#include "ui_callbacks.h"
#include "network.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Gère le clic sur le bouton de connexion.
 *
 * Cette fonction est appelée lorsque l'utilisateur clique sur le bouton de connexion.
 * Elle récupère l'adresse et le port saisis, tente de se connecter au serveur,
 * et met à jour l'interface en conséquence.
 *
 * @param widget Pointeur vers le widget GTK qui a déclenché l'événement.
 * @param data Pointeur vers l'état de l'application (`AppState`).
 */
void on_connect_button_clicked(GtkWidget *widget, gpointer data) {
    AppState *state = (AppState *)data;
    
    const char *host = gtk_entry_get_text(GTK_ENTRY(state->host_entry));
    const char *port_str = gtk_entry_get_text(GTK_ENTRY(state->port_entry));
    
    if (strlen(host) == 0 || strlen(port_str) == 0) {
        gtk_label_set_text(GTK_LABEL(state->status_label), 
                          "Veuillez remplir tous les champs");
        return;
    }
    
    int port = atoi(port_str);
    if (port <= 0 || port > 65535) {
        gtk_label_set_text(GTK_LABEL(state->status_label), 
                          "Port invalide (1-65535)");
        return;
    }
    
    gtk_label_set_text(GTK_LABEL(state->status_label), "Connexion en cours...");
    gtk_widget_set_sensitive(state->connect_button, FALSE);
    
    // Connexion en arrière-plan
    int sock = network_connect_to_server(host, port);
    if (sock < 0) {
        gtk_label_set_text(GTK_LABEL(state->status_label), 
                          "Erreur de connexion au serveur");
        gtk_widget_set_sensitive(state->connect_button, TRUE);
        return;
    }
    
    if (network_send_hello(sock) < 0) {
        gtk_label_set_text(GTK_LABEL(state->status_label), 
                          "Erreur lors de l'envoi du message Hello");
        close(sock);
        gtk_widget_set_sensitive(state->connect_button, TRUE);
        return;
    }
    
    state->sock = sock;
    app_state_set_state(state, STATE_CONNECTED);
    
    // Démarrer le thread réseau
    state->network_thread = g_thread_new("network", network_thread_func, state);
    
    gtk_label_set_text(GTK_LABEL(state->status_label), "Connecté !");
}

/**
 * @brief Gère le clic sur les boutons de mouvement (1, 2, ou 3 bâtonnets).
 *
 * Cette fonction est appelée lorsque l'utilisateur clique sur un bouton de mouvement.
 * Elle vérifie la validité du mouvement, le transmet au serveur, et met à jour l'interface.
 *
 * @param widget Pointeur vers le widget GTK qui a déclenché l'événement.
 * @param data Pointeur vers l'état de l'application (`AppState`).
 */
void on_move_button_clicked(GtkWidget *widget, gpointer data) {
    AppState *state = (AppState *)data;
    
    int move = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(widget), "move"));
    
    if (move < 1 || move > 3) return;
    
    // Vérifier qu'on ne prend pas plus que ce qui reste
    if (move > state->sticks_remaining) {
        char msg[128];
        snprintf(msg, sizeof(msg), 
                "Impossible de prendre %d bâtonnets (il n'en reste que %d)", 
                move, state->sticks_remaining);
        app_state_add_log(state, msg);
        return;
    }
    
    // Désactiver les boutons
    ui_enable_move_buttons(state, FALSE);
    
    // Envoyer le coup
    if (network_send_move(state->sock, move) < 0) {
        app_state_add_log(state, "Erreur lors de l'envoi du coup");
        ui_enable_move_buttons(state, TRUE);
        return;
    }
    
    char msg[128];
    snprintf(msg, sizeof(msg), "Vous prenez %d bâtonnet%s", 
            move, move > 1 ? "s" : "");
    app_state_add_log(state, msg);
}

/**
 * @brief Gère le clic sur le bouton d'abandon.
 *
 * Cette fonction est appelée lorsque l'utilisateur clique sur le bouton d'abandon.
 * Elle affiche une boîte de dialogue de confirmation et envoie un message d'abandon au serveur si confirmé.
 *
 * @param widget Pointeur vers le widget GTK qui a déclenché l'événement.
 * @param data Pointeur vers l'état de l'application (`AppState`).
 */
void on_give_up_button_clicked(GtkWidget *widget, gpointer data) {
    AppState *state = (AppState *)data;
    
    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(state->window),
        GTK_DIALOG_MODAL,
        GTK_MESSAGE_QUESTION,
        GTK_BUTTONS_YES_NO,
        "Êtes-vous sûr de vouloir abandonner ?"
    );
    
    int response = gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
    
    if (response == GTK_RESPONSE_YES) {
        network_send_give_up(state->sock);
        app_state_add_log(state, "Vous avez abandonné la partie");
    }
}

/**
 * @brief Gère le clic sur le bouton de quitter.
 *
 * Cette fonction est appelée lorsque l'utilisateur clique sur le bouton de quitter.
 * Elle libère les ressources de l'application et ferme la fenêtre principale.
 *
 * @param widget Pointeur vers le widget GTK qui a déclenché l'événement.
 * @param data Pointeur vers l'état de l'application (`AppState`).
 */
void on_quit_button_clicked(GtkWidget *widget, gpointer data) {
    AppState *state = (AppState *)data;
    app_state_free(state);
    gtk_main_quit();
}

/**
 * @brief Gère la fermeture de la fenêtre principale.
 *
 * Cette fonction est appelée lorsque l'utilisateur tente de fermer la fenêtre principale.
 * Elle libère les ressources de l'application et quitte la boucle principale GTK.
 *
 * @param widget Pointeur vers le widget GTK qui a déclenché l'événement.
 * @param event Pointeur vers l'événement GDK.
 * @param data Pointeur vers l'état de l'application (`AppState`).
 * @return gboolean `FALSE` pour indiquer que l'événement a été traité.
 */
gboolean on_window_delete(GtkWidget *widget, GdkEvent *event, gpointer data) {
    AppState *state = (AppState *)data;
    app_state_free(state);
    gtk_main_quit();
    return FALSE;
}









#include "ui_callbacks.h"
#include "network.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Gère le clic sur le bouton de connexion.
 *
 * Cette fonction est appelée lorsque l'utilisateur clique sur le bouton de connexion.
 * Elle récupère l'adresse et le port saisis, tente de se connecter au serveur,
 * et met à jour l'interface en conséquence.
 *
 * @param widget Pointeur vers le widget GTK qui a déclenché l'événement.
 * @param data Pointeur vers l'état de l'application (`AppState`).
 */
void on_connect_button_clicked(GtkWidget *widget, gpointer data) {
    AppState *state = (AppState *)data;

    const char *host = gtk_entry_get_text(GTK_ENTRY(state->host_entry));
    const char *port_str = gtk_entry_get_text(GTK_ENTRY(state->port_entry));

    if (strlen(host) == 0 || strlen(port_str) == 0) {
        gtk_label_set_text(GTK_LABEL(state->status_label),
                          "Veuillez remplir tous les champs");
        return;
    }

    int port = atoi(port_str);
    if (port <= 0 || port > 65535) {
        gtk_label_set_text(GTK_LABEL(state->status_label),
                          "Port invalide (1-65535)");
        return;
    }

    gtk_label_set_text(GTK_LABEL(state->status_label), "Connexion en cours...");
    gtk_widget_set_sensitive(state->connect_button, FALSE);

    int sock = network_connect_to_server(host, port);
    if (sock < 0) {
        gtk_label_set_text(GTK_LABEL(state->status_label),
                          "Erreur de connexion au serveur");
        gtk_widget_set_sensitive(state->connect_button, TRUE);
        return;
    }

    if (network_send_hello(sock) < 0) {
        gtk_label_set_text(GTK_LABEL(state->status_label),
                          "Erreur lors de l'envoi du message Hello");
        close(sock);
        gtk_widget_set_sensitive(state->connect_button, TRUE);
        return;
    }

    state->sock = sock;
    app_state_set_state(state, STATE_CONNECTED);

    state->network_thread = g_thread_new("network", network_thread_func, state);

    gtk_label_set_text(GTK_LABEL(state->status_label), "Connecté !");
}

/**
 * @brief Gère le clic sur les boutons de mouvement (1, 2, ou 3 bâtonnets).
 *
 * Cette fonction est appelée lorsque l'utilisateur clique sur un bouton de mouvement.
 * Elle vérifie la validité du mouvement, le transmet au serveur, et met à jour l'interface.
 *
 * @param widget Pointeur vers le widget GTK qui a déclenché l'événement.
 * @param data Pointeur vers l'état de l'application (`AppState`).
 */
void on_move_button_clicked(GtkWidget *widget, gpointer data) {
    AppState *state = (AppState *)data;

    int move = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(widget), "move"));

    if (move < 1 || move > 3) return;

    if (move > state->sticks_remaining) {
        char msg[128];
        snprintf(msg, sizeof(msg),
                "Impossible de prendre %d bâtonnets (il n'en reste que %d)",
                move, state->sticks_remaining);
        app_state_add_log(state, msg);
        return;
    }

    ui_enable_move_buttons(state, FALSE);

    if (network_send_move(state->sock, move) < 0) {
        app_state_add_log(state, "Erreur lors de l'envoi du coup");
        ui_enable_move_buttons(state, TRUE);
        return;
    }

    char msg[128];
    snprintf(msg, sizeof(msg), "Vous prenez %d bâtonnet%s",
            move, move > 1 ? "s" : "");
    app_state_add_log(state, msg);
}

/**
 * @brief Gère le clic sur le bouton d'abandon.
 *
 * Cette fonction est appelée lorsque l'utilisateur clique sur le bouton d'abandon.
 * Elle affiche une boîte de dialogue de confirmation et envoie un message d'abandon au serveur si confirmé.
 *
 * @param widget Pointeur vers le widget GTK qui a déclenché l'événement.
 * @param data Pointeur vers l'état de l'application (`AppState`).
 */
void on_give_up_button_clicked(GtkWidget *widget, gpointer data) {
    AppState *state = (AppState *)data;

    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(state->window),
        GTK_DIALOG_MODAL,
        GTK_MESSAGE_QUESTION,
        GTK_BUTTONS_YES_NO,
        "Êtes-vous sûr de vouloir abandonner ?"
    );

    int response = gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);

    if (response == GTK_RESPONSE_YES) {
        network_send_give_up(state->sock);
        app_state_add_log(state, "Vous avez abandonné la partie");
    }
}

/**
 * @brief Gère le clic sur le bouton de quitter.
 *
 * Cette fonction est appelée lorsque l'utilisateur clique sur le bouton de quitter.
 * Elle libère les ressources de l'application et ferme la fenêtre principale.
 *
 * @param widget Pointeur vers le widget GTK qui a déclenché l'événement.
 * @param data Pointeur vers l'état de l'application (`AppState`).
 */
void on_quit_button_clicked(GtkWidget *widget, gpointer data) {
    AppState *state = (AppState *)data;
    app_state_free(state);
    gtk_main_quit();
}

/**
 * @brief Gère la fermeture de la fenêtre principale.
 *
 * Cette fonction est appelée lorsque l'utilisateur tente de fermer la fenêtre principale.
 * Elle libère les ressources de l'application et quitte la boucle principale GTK.
 *
 * @param widget Pointeur vers le widget GTK qui a déclenché l'événement.
 * @param event Pointeur vers l'événement GDK.
 * @param data Pointeur vers l'état de l'application (`AppState`).
 * @return gboolean `FALSE` pour indiquer que l'événement a été traité.
 */
gboolean on_window_delete(GtkWidget *widget, GdkEvent *event, gpointer data) {
    AppState *state = (AppState *)data;
    app_state_free(state);
    gtk_main_quit();
    return FALSE;
}

/**
 * @brief Dessine le plateau de jeu.
 *
 * Cette fonction est appelée pour dessiner le plateau de jeu, représentant les bâtonnets restants.
 * Elle utilise Cairo pour dessiner les bâtonnets avec des ombres et des bordures.
 *
 * @param widget Pointeur vers le widget GTK où le dessin est effectué.
 * @param cr Contexte de dessin Cairo.
 * @param data Pointeur vers l'état de l'application (`AppState`).
 * @return gboolean `FALSE` pour indiquer que l'événement a été traité.
 */
gboolean on_plateau_draw(GtkWidget *widget, cairo_t *cr, gpointer data) {
    AppState *state = (AppState *)data;
    
    int width = gtk_widget_get_allocated_width(widget);
    int height = gtk_widget_get_allocated_height(widget);
    
    // Fond
    cairo_set_source_rgb(cr, 0.95, 0.95, 0.95);
    cairo_paint(cr);
    
    // Dessiner les bâtonnets
    int sticks = state->sticks_remaining;
    if (sticks <= 0) return FALSE;
    
    int stick_width = 10;
    int stick_height = 100;
    int spacing = 15;
    int total_width = sticks * stick_width + (sticks - 1) * spacing;
    int start_x = (width - total_width) / 2;
    int start_y = (height - stick_height) / 2;
    
    for (int i = 0; i < sticks; i++) {
        int x = start_x + i * (stick_width + spacing);
        
        // Ombre
        cairo_set_source_rgba(cr, 0, 0, 0, 0.2);
        cairo_rectangle(cr, x + 2, start_y + 2, stick_width, stick_height);
        cairo_fill(cr);
        
        // Bâtonnet
        cairo_set_source_rgb(cr, 0.6, 0.4, 0.2);
        cairo_rectangle(cr, x, start_y, stick_width, stick_height);
        cairo_fill(cr);
        
        // Bordure
        cairo_set_source_rgb(cr, 0.4, 0.2, 0.1);
        cairo_set_line_width(cr, 2);
        cairo_rectangle(cr, x, start_y, stick_width, stick_height);
        cairo_stroke(cr);
    }
    
    return FALSE;
}

/**
 * @brief Traite un message de bienvenue reçu du serveur.
 *
 * Cette fonction est appelée lorsqu'un message de bienvenue est reçu du serveur.
 * Elle met à jour l'état de l'application et ajoute un message dans les logs.
 *
 * @param state Pointeur vers l'état de l'application (`AppState`).
 * @param player Numéro du joueur attribué par le serveur.
 */
void ui_handle_welcome(AppState *state, int player) {
    state->player_number = player;
    char msg[128];
    snprintf(msg, sizeof(msg), "Connecté en tant que joueur %d", player);
    app_state_add_log(state, msg);
}

/**
 * @brief Traite un message de mise en attente reçu du serveur.
 *
 * Cette fonction est appelée lorsqu'un message de mise en attente est reçu du serveur.
 * Elle met à jour l'interface pour afficher l'écran d'attente.
 *
 * @param state Pointeur vers l'état de l'application (`AppState`).
 */
void ui_handle_standby(AppState *state) {
    app_state_set_state(state, STATE_WAITING);
    gtk_stack_set_visible_child_name(GTK_STACK(state->stack), "waiting");
    app_state_add_log(state, "En attente d'un second joueur...");
}

/**
 * @brief Traite un message de début de partie reçu du serveur.
 *
 * Cette fonction est appelée lorsqu'un message de début de partie est reçu du serveur.
 * Elle met à jour l'interface pour afficher l'écran de jeu et initialise l'état de la partie.
 *
 * @param state Pointeur vers l'état de l'application (`AppState`).
 * @param name Nom du joueur attribué par le serveur.
 */
void ui_handle_begin(AppState *state, const char *name) {
    strncpy(state->player_name, name, sizeof(state->player_name));
    app_state_set_state(state, STATE_PLAYING);
    gtk_stack_set_visible_child_name(GTK_STACK(state->stack), "game");
    
    char msg[128];
    snprintf(msg, sizeof(msg), "La partie commence ! Vous êtes %s", name);
    app_state_add_log(state, msg);
    
    state->sticks_remaining = 21;
    ui_update_game_screen(state);
}

/**
 * @brief Traite un message indiquant que c'est au tour du joueur.
 *
 * Cette fonction est appelée lorsqu'un message indiquant que c'est au tour du joueur est reçu.
 * Elle active les boutons de mouvement et met à jour l'interface.
 *
 * @param state Pointeur vers l'état de l'application (`AppState`).
 */
void ui_handle_give_tour(AppState *state) {
    state->current_player = state->player_number;
    app_state_add_log(state, "=== C'est votre tour ! ===");
    ui_enable_move_buttons(state, TRUE);
    gtk_label_set_markup(GTK_LABEL(state->info_label), 
                        "<b><span foreground='green'>C'est votre tour !</span></b>");
}

/**
 * @brief Traite un message de mise à jour du jeu reçu du serveur.
 *
 * Cette fonction est appelée lorsqu'un message de mise à jour du jeu est reçu du serveur.
 * Elle met à jour l'état du jeu et l'interface utilisateur.
 *
 * @param state Pointeur vers l'état de l'application (`AppState`).
 * @param remaining Nombre de bâtonnets restants.
 * @param last_move Dernier mouvement effectué.
 * @param plateau Représentation textuelle du plateau.
 */
void ui_handle_maj(AppState *state, int remaining, int last_move, const char *plateau) {
    app_state_update_sticks(state, remaining, last_move);
    
    // CORRECTION LOGIQUE LOGS :
    // Si current_player == mon numéro, ça veut dire que C'ETAIT mon tour
    // donc le coup vient de MOI. Comme j'ai déjà loggué "Vous prenez..." dans le clic bouton,
    // je ne fais rien.
    
    // Si current_player != mon numéro, c'est l'adversaire qui avait la main.
    if (state->current_player != state->player_number && last_move > 0) {
        char msg[256];
        snprintf(msg, sizeof(msg), 
                "L'adversaire a pris %d bâtonnet%s. Reste: %d", 
                last_move, last_move > 1 ? "s" : "", remaining);
        app_state_add_log(state, msg);
    }
    
    ui_update_game_screen(state);
    
    // On désactive les boutons par sécurité après chaque mise à jour
    // Ils ne seront réactivés que si on reçoit "GIVE_TOUR" ensuite
    ui_enable_move_buttons(state, FALSE); 
    
    gtk_label_set_text(GTK_LABEL(state->info_label), "En attente...");
}

/**
 * @brief Traite un message de fin de partie reçu du serveur.
 *
 * Cette fonction est appelée lorsqu'un message de fin de partie est reçu du serveur.
 * Elle met à jour l'interface pour afficher l'écran de fin de partie et le gagnant.
 *
 * @param state Pointeur vers l'état de l'application (`AppState`).
 * @param winner Nom du gagnant.
 */
void ui_handle_finish(AppState *state, const char *winner) {
    app_state_set_winner(state, winner);
    
    char msg[256];
    snprintf(msg, sizeof(msg), "=== Partie terminée ! Vainqueur: %s ===", winner);
    app_state_add_log(state, msg);
    
    char result_text[512];
    if (strcmp(winner, state->player_name) == 0) {
        snprintf(result_text, sizeof(result_text), 
                "🎉 Victoire ! 🎉\n\nFélicitations %s, vous avez gagné !", winner);
    } else {
        snprintf(result_text, sizeof(result_text), 
                "Défaite\n\n%s a gagné la partie.", winner);
    }
    
    gtk_label_set_text(GTK_LABEL(state->result_label), result_text);
    gtk_stack_set_visible_child_name(GTK_STACK(state->stack), "finish");
}

/**
 * @brief Traite un message de déconnexion reçu du serveur.
 *
 * Cette fonction est appelée lorsqu'un message de déconnexion est reçu du serveur.
 * Elle ajoute un message dans les logs pour informer l'utilisateur.
 *
 * @param state Pointeur vers l'état de l'application (`AppState`).
 */
void ui_handle_deco(AppState *state) {
    app_state_add_log(state, "Déconnexion du serveur");
}

/**
 * @brief Traite une erreur réseau.
 *
 * Cette fonction est appelée lorsqu'une erreur réseau se produit.
 * Elle affiche une boîte de dialogue d'erreur et ajoute un message dans les logs.
 *
 * @param state Pointeur vers l'état de l'application (`AppState`).
 * @param error_msg Message d'erreur à afficher.
 */
void ui_handle_error(AppState *state, const char *error_msg) {
    app_state_add_log(state, error_msg);
    
    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(state->window),
        GTK_DIALOG_MODAL,
        GTK_MESSAGE_ERROR,
        GTK_BUTTONS_OK,
        "%s", error_msg
    );
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

/**
 * @brief Met à jour l'écran de jeu.
 *
 * Cette fonction met à jour l'interface de jeu avec le nombre de bâtonnets restants
 * et redessine le plateau.
 *
 * @param state Pointeur vers l'état de l'application (`AppState`).
 */
void ui_update_game_screen(AppState *state) {
    char sticks_text[64];
    snprintf(sticks_text, sizeof(sticks_text), 
            "Bâtonnets restants: %d", state->sticks_remaining);
    gtk_label_set_text(GTK_LABEL(state->sticks_label), sticks_text);
    
    // Redessiner le plateau
    gtk_widget_queue_draw(state->plateau_drawing);
    
    // CORRECTION ICI : On a supprimé les lignes gtk_widget_set_sensitive...
    // C'est ui_enable_move_buttons qui doit décider, pas cette fonction.
}

/**
 * @brief Active ou désactive les boutons de mouvement.
 *
 * Cette fonction active ou désactive les boutons de mouvement en fonction du nombre
 * de bâtonnets restants et de l'état du jeu.
 *
 * @param state Pointeur vers l'état de l'application (`AppState`).
 * @param enabled Booléen indiquant si les boutons doivent être activés.
 */
void ui_enable_move_buttons(AppState *state, gboolean enabled) {
    gtk_widget_set_sensitive(state->button_1, 
                            enabled && state->sticks_remaining >= 1);
    gtk_widget_set_sensitive(state->button_2, 
                            enabled && state->sticks_remaining >= 2);
    gtk_widget_set_sensitive(state->button_3, 
                            enabled && state->sticks_remaining >= 3);
}