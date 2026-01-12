#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <gtk/gtk.h>

typedef enum {
    STATE_DISCONNECTED,
    STATE_CONNECTED,
    STATE_WAITING,
    STATE_PLAYING,
    STATE_FINISHED
} GameState;

typedef struct {
    int sock;
    GameState state;
    int player_number;
    int current_player;
    int sticks_remaining;
    int last_move;
    char player_name[8];
    char opponent_name[8];
    char winner[25];
    
    // Références aux widgets GTK
    GtkWidget *window;
    GtkWidget *stack;
    GtkWidget *connect_screen;
    GtkWidget *waiting_screen;
    GtkWidget *game_screen;
    GtkWidget *finish_screen;
    
    // Widgets de l'écran de connexion
    GtkWidget *host_entry;
    GtkWidget *port_entry;
    GtkWidget *connect_button;
    GtkWidget *status_label;
    
    // Widgets de l'écran de jeu
    GtkWidget *sticks_label;
    GtkWidget *plateau_drawing;
    GtkWidget *info_label;
    GtkWidget *button_1;
    GtkWidget *button_2;
    GtkWidget *button_3;
    GtkWidget *give_up_button;
    GtkWidget *log_textview;
    
    // Widgets de l'écran de fin
    GtkWidget *result_label;
    
    // Thread réseau
    GThread *network_thread;
    gboolean should_stop;
    GMutex mutex;
} AppState;

// Initialisation et nettoyage
AppState* app_state_new(void);
void app_state_free(AppState *state);

// Gestion de l'état
void app_state_set_state(AppState *state, GameState new_state);
void app_state_update_sticks(AppState *state, int remaining, int last_move);
void app_state_set_winner(AppState *state, const char *winner);

// Log
void app_state_add_log(AppState *state, const char *message);

#endif