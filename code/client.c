#include <gtk/gtk.h>
#include "game_state.h"
#include "ui_callbacks.h"
#include "network.h"

/**
 * @brief Crée l'écran de connexion pour l'application.
 *
 * Cette fonction initialise et configure l'interface graphique de l'écran de connexion,
 * incluant les champs pour l'adresse du serveur et le port, ainsi qu'un bouton de connexion.
 *
 * @param state Pointeur vers l'état de l'application.
 * @return GtkWidget* Une boîte GTK contenant tous les éléments de l'écran de connexion.
 */
static GtkWidget* create_connect_screen(AppState *state) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20); // On créer une nouvelle box (définition de la variable box),
    // GTK_ORIENTATION_VERTICIAL signifie que les éléments ajouter seront empiler et espacer de 20 px

    // Designe graphique de l'interface
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER); // Centre box horizontalement
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER); // Centre box verticalement

    // Ajoute une marge de 50 pixels tout autour de la boîte pour que le contenu
    gtk_widget_set_margin_start(box, 50);
    gtk_widget_set_margin_end(box, 50);
    gtk_widget_set_margin_top(box, 50);
    gtk_widget_set_margin_bottom(box, 50);
    
    // Titre
    GtkWidget *title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title), "<span size='xx-large' weight='bold'>Jeu de Nim</span>"); // Applique du style sur le titre
    
    // Ajoute le titre en haut de la boite (FALSE, FALSE = ne prend pas tout l'espace vide)
    gtk_box_pack_start(GTK_BOX(box), title, FALSE, FALSE, 0);
    
    // Grille pour les champs
    GtkWidget *grid = gtk_grid_new(); // Crée une nouvelle grille 
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10); // 10 px entre ligne
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10); // 10 px entre colonne
    gtk_widget_set_halign(grid, GTK_ALIGN_CENTER); // Centre la grille
    
    // Champ hôte
    GtkWidget *host_label = gtk_label_new("Adresse du serveur:");
    gtk_widget_set_halign(host_label, GTK_ALIGN_END); // Aligne le texte à droite
    state->host_entry = gtk_entry_new(); // Crée le champ de saisie utilisateur
    gtk_entry_set_text(GTK_ENTRY(state->host_entry), "127.0.0.1"); // Default entry
    gtk_entry_set_width_chars(GTK_ENTRY(state->host_entry), 20); // Largeur visuelle
    gtk_grid_attach(GTK_GRID(grid), host_label, 0, 0, 1, 1); // Col 0 ligne 0
    gtk_grid_attach(GTK_GRID(grid), state->host_entry, 1, 0, 1, 1); // Col 1 ligne 0
    
    // Champ port
    GtkWidget *port_label = gtk_label_new("Port:");
    gtk_widget_set_halign(port_label, GTK_ALIGN_END); // Aligne le texte à droite
    state->port_entry = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(state->port_entry), "12345"); // Port par défaut
    gtk_entry_set_width_chars(GTK_ENTRY(state->port_entry), 20);
    gtk_grid_attach(GTK_GRID(grid), port_label, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), state->port_entry, 1, 1, 1, 1);
    
    gtk_box_pack_start(GTK_BOX(box), grid, FALSE, FALSE, 0);
    
    // Bouton de connexion
    state->connect_button = gtk_button_new_with_label("Se connecter");
    gtk_widget_set_size_request(state->connect_button, 200, 40); // Force une taille fixe (Largeur, Hauteur)
    g_signal_connect(state->connect_button, "clicked", G_CALLBACK(on_connect_button_clicked), state);
    gtk_box_pack_start(GTK_BOX(box), state->connect_button, FALSE, FALSE, 0); // Ajoute le bouton à la boîte
    
    // Label de statut
    state->status_label = gtk_label_new("");
    gtk_box_pack_start(GTK_BOX(box), state->status_label, FALSE, FALSE, 0);
    
    return box; // Affiche l'écran
}

/**
 * @brief Crée l'écran d'attente pour l'application.
 *
 * Cette fonction initialise et configure l'interface graphique de l'écran d'attente,
 * qui s'affiche lorsqu'un joueur attend un adversaire.
 *
 * @param state Pointeur vers l'état de l'application.
 * @return GtkWidget* Une boîte GTK contenant tous les éléments de l'écran d'attente.
 */
static GtkWidget* create_waiting_screen(AppState *state) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20); // On créer une nouvelle box (interface de chargement)
    // Centre la boîte et son contenue
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);
    // Information
    GtkWidget *label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(label), "<span size='x-large'>En attente d'un second joueur...</span>");
    gtk_box_pack_start(GTK_BOX(box), label, FALSE, FALSE, 0);
    
    // Animation de chargement
    GtkWidget *spinner = gtk_spinner_new();
    gtk_spinner_start(GTK_SPINNER(spinner)); // Lance l'animation immédiatement
    gtk_widget_set_size_request(spinner, 50, 50); // Taille visible (50x50 px)
    gtk_box_pack_start(GTK_BOX(box), spinner, FALSE, FALSE, 0); // Ajoute le spinner dans la boîte
    
    return box; // Print l'écran (affichage)
}

/**
 * @brief Crée l'écran de jeu pour l'application.
 *
 * Cette fonction initialise et configure l'interface graphique de l'écran de jeu,
 * incluant le plateau, les boutons de mouvement, et l'historique des actions.
 *
 * @param state Pointeur vers l'état de l'application.
 * @return GtkWidget* Une boîte GTK contenant tous les éléments de l'écran de jeu.
 */
static GtkWidget* create_game_screen(AppState *state) {
    // Dimension box
    GtkWidget *main_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10); // Créer la boite
    // Marge de 10px sur les bords
    gtk_widget_set_margin_start(main_box, 10);
    gtk_widget_set_margin_end(main_box, 10);
    gtk_widget_set_margin_top(main_box, 10);
    gtk_widget_set_margin_bottom(main_box, 10);
    
    // Zone de gauche: plateau et contrôles
    GtkWidget *left_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15); // Colonne verticale pour les contrôles de jeu
    gtk_widget_set_hexpand(left_box, TRUE); // Prend toute la largeur
    
    // Label nombre de bâtonnets
    state->sticks_label = gtk_label_new("Bâtonnets restants: 21");
    PangoAttrList *attrs = pango_attr_list_new(); // créer une liste de styles
    PangoAttribute *attr = pango_attr_size_new(16 * PANGO_SCALE); // Style taille 16
    pango_attr_list_insert(attrs, attr); // Ajoute la taille à la liste
    gtk_label_set_attributes(GTK_LABEL(state->sticks_label), attrs);
    pango_attr_list_unref(attrs); // Nettoie la mémoire
    gtk_box_pack_start(GTK_BOX(left_box), state->sticks_label, FALSE, FALSE, 0);
    
    // Zone de dessin du plateau
    state->plateau_drawing = gtk_drawing_area_new(); // Zone avec batons
    gtk_widget_set_size_request(state->plateau_drawing, 600, 200); // taille de la zone
    g_signal_connect(state->plateau_drawing, "draw", G_CALLBACK(on_plateau_draw), state);
    GtkWidget *frame = gtk_frame_new(NULL); // créer une bordure
    gtk_container_add(GTK_CONTAINER(frame), state->plateau_drawing); // Batonnets dans la bordure
    gtk_box_pack_start(GTK_BOX(left_box), frame, TRUE, TRUE, 0);
    
    // Label d'information
    state->info_label = gtk_label_new("En attente...");
    gtk_box_pack_start(GTK_BOX(left_box), state->info_label, FALSE, FALSE, 0);
    
    // Boutons de mouvement
    GtkWidget *button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_set_halign(button_box, GTK_ALIGN_CENTER);
    
    state->button_1 = gtk_button_new_with_label("Prendre 1");
    gtk_widget_set_size_request(state->button_1, 120, 40);
    g_object_set_data(G_OBJECT(state->button_1), "move", GINT_TO_POINTER(1));
    g_signal_connect(state->button_1, "clicked", 
                    G_CALLBACK(on_move_button_clicked), state);
    gtk_box_pack_start(GTK_BOX(button_box), state->button_1, FALSE, FALSE, 0);
    
    state->button_2 = gtk_button_new_with_label("Prendre 2");
    gtk_widget_set_size_request(state->button_2, 120, 40);
    g_object_set_data(G_OBJECT(state->button_2), "move", GINT_TO_POINTER(2));
    g_signal_connect(state->button_2, "clicked", 
                    G_CALLBACK(on_move_button_clicked), state);
    gtk_box_pack_start(GTK_BOX(button_box), state->button_2, FALSE, FALSE, 0);
    
    state->button_3 = gtk_button_new_with_label("Prendre 3");
    gtk_widget_set_size_request(state->button_3, 120, 40);
    g_object_set_data(G_OBJECT(state->button_3), "move", GINT_TO_POINTER(3));
    g_signal_connect(state->button_3, "clicked", 
                    G_CALLBACK(on_move_button_clicked), state);
    gtk_box_pack_start(GTK_BOX(button_box), state->button_3, FALSE, FALSE, 0);
    
    gtk_box_pack_start(GTK_BOX(left_box), button_box, FALSE, FALSE, 0);
    
    // Bouton abandonner
    state->give_up_button = gtk_button_new_with_label("Abandonner");
    gtk_widget_set_halign(state->give_up_button, GTK_ALIGN_CENTER);
    g_signal_connect(state->give_up_button, "clicked", 
                    G_CALLBACK(on_give_up_button_clicked), state);
    gtk_box_pack_start(GTK_BOX(left_box), state->give_up_button, FALSE, FALSE, 0);
    
    ui_enable_move_buttons(state, FALSE);
    
    gtk_box_pack_start(GTK_BOX(main_box), left_box, TRUE, TRUE, 0);
    
    // Zone de droite: log
    GtkWidget *right_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_size_request(right_box, 300, -1);
    
    GtkWidget *log_label = gtk_label_new("Historique");
    gtk_widget_set_halign(log_label, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(right_box), log_label, FALSE, FALSE, 0);
    
    state->log_textview = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(state->log_textview), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(state->log_textview), GTK_WRAP_WORD);
    
    GtkWidget *scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scrolled), state->log_textview);
    gtk_box_pack_start(GTK_BOX(right_box), scrolled, TRUE, TRUE, 0);
    
    gtk_box_pack_start(GTK_BOX(main_box), right_box, FALSE, TRUE, 0);
    
    return main_box;
}


/**
 * @brief Point d'entrée principal de l'application.
 *
 * Cette fonction initialise GTK, crée la fenêtre principale, et configure les différents écrans
 * de l'application (connexion, attente, jeu, fin).
 *
 * @param argc Nombre d'arguments en ligne de commande.
 * @param argv Tableau des arguments en ligne de commande.
 * @return int Code de retour de l'application.
 */
static GtkWidget* create_finish_screen(AppState *state) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);
    
    state->result_label = gtk_label_new("");
    PangoAttrList *attrs = pango_attr_list_new();
    PangoAttribute *attr = pango_attr_size_new(20 * PANGO_SCALE);
    pango_attr_list_insert(attrs, attr);
    gtk_label_set_attributes(GTK_LABEL(state->result_label), attrs);
    pango_attr_list_unref(attrs);
    gtk_box_pack_start(GTK_BOX(box), state->result_label, FALSE, FALSE, 0);
    
    GtkWidget *quit_button = gtk_button_new_with_label("Quitter");
    gtk_widget_set_size_request(quit_button, 150, 40);
    g_signal_connect(quit_button, "clicked", 
                    G_CALLBACK(on_quit_button_clicked), state);
    gtk_box_pack_start(GTK_BOX(box), quit_button, FALSE, FALSE, 0);
    
    return box;
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    
    // Créer l'état de l'application
    AppState *state = app_state_new();
    
    // Fenêtre principale
    state->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(state->window), "Jeu de Nim");
    gtk_window_set_default_size(GTK_WINDOW(state->window), 900, 600);
    gtk_window_set_position(GTK_WINDOW(state->window), GTK_WIN_POS_CENTER);
    g_signal_connect(state->window, "delete-event", 
                    G_CALLBACK(on_window_delete), state);
    
    // Stack pour les différents écrans
    state->stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(state->stack), 
                                  GTK_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT);
    gtk_stack_set_transition_duration(GTK_STACK(state->stack), 300);
    
    // Créer et ajouter tous les écrans
    state->connect_screen = create_connect_screen(state);
    gtk_stack_add_named(GTK_STACK(state->stack), state->connect_screen, "connect");
    
    state->waiting_screen = create_waiting_screen(state);
    gtk_stack_add_named(GTK_STACK(state->stack), state->waiting_screen, "waiting");
    
    state->game_screen = create_game_screen(state);
    gtk_stack_add_named(GTK_STACK(state->stack), state->game_screen, "game");
    
    state->finish_screen = create_finish_screen(state);
    gtk_stack_add_named(GTK_STACK(state->stack), state->finish_screen, "finish");
    
    // Afficher l'écran de connexion au démarrage
    gtk_stack_set_visible_child_name(GTK_STACK(state->stack), "connect");
    
    gtk_container_add(GTK_CONTAINER(state->window), state->stack);
    gtk_widget_show_all(state->window);
    
    gtk_main();
    
    return 0;
}