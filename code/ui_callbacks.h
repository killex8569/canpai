#ifndef UI_CALLBACKS_H
#define UI_CALLBACKS_H

#include "game_state.h"

// Callbacks des boutons
void on_connect_button_clicked(GtkWidget *widget, gpointer data);
void on_move_button_clicked(GtkWidget *widget, gpointer data);
void on_give_up_button_clicked(GtkWidget *widget, gpointer data);
void on_quit_button_clicked(GtkWidget *widget, gpointer data);
gboolean on_window_delete(GtkWidget *widget, GdkEvent *event, gpointer data);

// Dessin du plateau
gboolean on_plateau_draw(GtkWidget *widget, cairo_t *cr, gpointer data);

// Handlers des messages réseau (appelés depuis le thread GTK via g_idle_add)
void ui_handle_welcome(AppState *state, int player);
void ui_handle_standby(AppState *state);
void ui_handle_begin(AppState *state, const char *name);
void ui_handle_give_tour(AppState *state);
void ui_handle_maj(AppState *state, int remaining, int last_move, const char *plateau);
void ui_handle_finish(AppState *state, const char *winner);
void ui_handle_deco(AppState *state);
void ui_handle_error(AppState *state, const char *error_msg);

// Mise à jour de l'interface
void ui_update_game_screen(AppState *state);
void ui_enable_move_buttons(AppState *state, gboolean enabled);

#endif