
| Sens de l'instruction | Type de message | Details                                                |
| --------------------- | --------------- | ------------------------------------------------------ |
| Client --> Serveur    | Hello           | Demande de connexion                                   |
| Serveur --> Client    | Welcome         | Validation de connexion                                |
| Serveur --> Client    | Stand_by        | Attente du second joueur                               |
| Serveur --> Client    | Begin           | Start game                                             |
| Serveur --> Client    | Give_tour       | Donne la permissions pour agir (son tour)              |
| Client --> Serveur    | Drink           | Retirer Une ou plusieurs flûte                         |
| Serveur --> Client    | MAJ             | Etat du plateau et cbm de coupe(s) à / ont été joué(s) |
| Serveur --> Client    | Finish          | Fin de la partie et annonce gagnant                    |
| Serveur --> Client    | Deco            | Deconnexion                                            |
| Client --> Serveur    | Give_up         | Abandon / Client déconnecter                           |
