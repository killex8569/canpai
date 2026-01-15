#include "game_state.h"
#include <string.h>
#include <stdio.h>

/**
 * @brief Crée et initialise une nouvelle instance de l'état de l'application.
 *
 * Cette fonction alloue et initialise une nouvelle structure `AppState` avec des valeurs par défaut.
 * Elle est utilisée pour démarrer une nouvelle session de jeu.
 *
 * @return AppState* Pointeur vers la nouvelle instance de `AppState`.
 */
AppState* app_state_new(void) {
    AppState *state = g_new0(AppState, 1);
    state->sock = -1;
    state->state = STATE_DISCONNECTED;
    state->player_number = 0;
    state->current_player = 0;
    state->sticks_remaining = 0;
    state->last_move = 0;
    state->should_stop = FALSE;
    g_mutex_init(&state->mutex);
    return state;
}

/**
 * @brief Libère les ressources associées à une instance de `AppState`.
 *
 * Cette fonction ferme proprement la connexion réseau, arrête le thread réseau si nécessaire,
 * et libère la mémoire allouée pour l'état de l'application.
 *
 * @param state Pointeur vers l'instance de `AppState` à libérer.
 */
void app_state_free(AppState *state) {
    if (!state) return;
    
    g_mutex_lock(&state->mutex);
    state->should_stop = TRUE;
    g_mutex_unlock(&state->mutex);
    
    if (state->network_thread) {
        g_thread_join(state->network_thread);
    }
    
    if (state->sock >= 0) {
        close(state->sock);
    }
    
    g_mutex_clear(&state->mutex);
    g_free(state);
}

/**
 * @brief Met à jour l'état du jeu dans `AppState`.
 *
 * Cette fonction permet de changer l'état actuel du jeu (par exemple, connecté, en attente, en cours, terminé).
 * Elle est thread-safe grâce à l'utilisation d'un mutex.
 *
 * @param state Pointeur vers l'instance de `AppState`.
 * @param new_state Nouvel état du jeu.
 */
void app_state_set_state(AppState *state, GameState new_state) {
    g_mutex_lock(&state->mutex);
    state->state = new_state;
    g_mutex_unlock(&state->mutex);
}

/**
 * @brief Met à jour le nombre de bâtonnets restants et le dernier mouvement effectué.
 *
 * Cette fonction est utilisée pour synchroniser l'état du jeu entre les joueurs,
 * en mettant à jour le nombre de bâtonnets restants et le dernier mouvement joué.
 *
 * @param state Pointeur vers l'instance de `AppState`.
 * @param remaining Nombre de bâtonnets restants.
 * @param last_move Dernier mouvement effectué (nombre de bâtonnets pris).
 */
void app_state_update_sticks(AppState *state, int remaining, int last_move) {
    g_mutex_lock(&state->mutex);
    state->sticks_remaining = remaining;
    state->last_move = last_move;
    g_mutex_unlock(&state->mutex);
}


/**
 * @brief Définit le gagnant de la partie et met à jour l'état du jeu.
 *
 * Cette fonction enregistre le nom du gagnant et passe l'état du jeu à `STATE_FINISHED`.
 * Elle est appelée à la fin d'une partie pour indiquer qui a gagné.
 *
 * @param state Pointeur vers l'instance de `AppState`.
 * @param winner Chaîne de caractères représentant le nom du gagnant.
 */
void app_state_set_winner(AppState *state, const char *winner) {
    g_mutex_lock(&state->mutex);
    snprintf(state->winner, sizeof(state->winner), "%s", winner);
    state->state = STATE_FINISHED;
    g_mutex_unlock(&state->mutex);
}

/**
 * @brief Ajoute un message à l'historique des logs de la partie.
 *
 * Cette fonction insère un message dans la zone de texte dédiée à l'historique des actions de la partie.
 * Elle est utilisée pour afficher les événements importants (mouvements, messages système, etc.).
 *
 * @param state Pointeur vers l'instance de `AppState`.
 * @param message Chaîne de caractères à ajouter à l'historique.
 */
void app_state_add_log(AppState *state, const char *message) {
    if (!state->log_textview) return;
    
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(state->log_textview));
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buffer, &end);
    
    char timestamped[512];
    snprintf(timestamped, sizeof(timestamped), "%s\n", message);
    gtk_text_buffer_insert(buffer, &end, timestamped, -1);
    
    // Auto-scroll vers le bas
    GtkTextMark *mark = gtk_text_buffer_get_insert(buffer);
    gtk_text_view_scroll_mark_onscreen(GTK_TEXT_VIEW(state->log_textview), mark);
}