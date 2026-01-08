
| Sens de l'instruction | Type de message | Details                                                | Data                              | Traitement une fois reçu                       | Renvoi                |
| --------------------- | --------------- | ------------------------------------------------------ | --------------------------------- | ---------------------------------------------- | --------------------- |
| Client --> Serveur    | Hello           | Demande de connexion                                   | int id = 0                        | réceptionner la demande                        | Welcome               |
| Serveur --> Client    | Welcome         | Validation de connexion                                | int id = 1                        | validation de la connexion<br>afficher message |                       |
| Serveur --> Client    | Stand_by        | Attente du second joueur                               | int id = 2                        | afficher message                               |                       |
| Serveur --> Client    | Begin           | Start game                                             | int id = 3<br>char nomJoueur\[8]  | afficher message<br>afficher nom du joueur     | Give_tour             |
| Serveur --> Client    | Give_tour       | Donne la permissions pour agir (son tour)              | int id = 4<br>                    | afficher message<br>attendre input utilisateur | Move                  |
| Client --> Serveur    | Move            | Boire entre une et trois flutes                        | int id = 5<br>int move            | soustraire le move au nombre total<br>         | MAJ                   |
| Serveur --> Client    | MAJ             | Etat du plateau et cbm de coupe(s) à / ont été joué(s) | int id = 6<br>char plateau\[13]   | afficher message                               | Give_tour \|\| Finish |
| Serveur --> Client    | Finish          | Fin de la partie et annonce gagnant                    | int id = 7<br>char vainqueur\[25] | afficher message                               | Deco                  |
| Serveur --> Client    | Deco            | Deconnexion                                            | int id = 8                        | afficher message                               |                       |
| Client --> Serveur    | Give_up         | Abandon / Client déconnecter                           | int id = 9                        | couper la connexion                            | Finish                |
