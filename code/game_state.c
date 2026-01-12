#include "game_state.h"
#include <string.h>
#include <stdio.h>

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

void app_state_set_state(AppState *state, GameState new_state) {
    g_mutex_lock(&state->mutex);
    state->state = new_state;
    g_mutex_unlock(&state->mutex);
}

void app_state_update_sticks(AppState *state, int remaining, int last_move) {
    g_mutex_lock(&state->mutex);
    state->sticks_remaining = remaining;
    state->last_move = last_move;
    g_mutex_unlock(&state->mutex);
}

void app_state_set_winner(AppState *state, const char *winner) {
    g_mutex_lock(&state->mutex);
    snprintf(state->winner, sizeof(state->winner), "%s", winner);
    state->state = STATE_FINISHED;
    g_mutex_unlock(&state->mutex);
}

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