# Cahier des charges

## Présentation générale du projet

Ce document décrit les règles, les objectifs et les contraintes techniques du projet de jeu de bâtonnets, conformément au cahier des charges. L’objectif est de concevoir une application client-serveur robuste, développée en langage C, intégrant une interface graphique et reposant sur une architecture réseau maîtrisée.

---

## Règles du jeu

Le jeu repose sur un principe simple et déterministe :

- Un nombre initial de bâtonnets (21 batonnets) est défini.
- Deux joueurs s’affrontent en alternance.
- À chaque tour, un joueur doit retirer **entre 1 et 3 bâtonnets**.
- Le joueur qui **retire le dernier bâtonnet perd la partie**.
- Le joueur qui commence la partie est **sélectionné aléatoirement** par le serveur.

Ces règles sont strictement appliquées et validées côté serveur afin de garantir l’équité et l’intégrité de la partie.

---

## Technique

### Besoins fonctionnels

Les besoins fonctionnels identifiés pour ce projet sont les suivants :

- Acceptation simultanée de **deux connexions clientes distinctes** par le serveur.
- Initialisation et démarrage contrôlé de la partie par le serveur.
- Possibilité pour chaque joueur de retirer **entre 1 et 3 bâtonnets**, uniquement lorsque c’est son tour.
- Mise à jour synchronisée de l’état du plateau de jeu, côté serveur et côté clients.
- Détection de la fin de partie lorsque le nombre de bâtonnets atteint zéro.
- Envoi d’un message de fin de partie aux clients, incluant la désignation du gagnant.
- Déconnexion propre et contrôlée des deux clients à l’issue de la partie.

---

### Contraintes techniques

Les contraintes techniques imposées au projet sont les suivantes :

- Développement exclusivement en **langage C**.
- Utilisation de **GitLab** pour le versionnement du code source.
- Mise en œuvre de **GTK** pour la réalisation de l’interface graphique cliente.
- Conception et implémentation d’un **protocole applicatif** dédié.
- Utilisation de **sockets Linux** pour la communication réseau.
- Architecture imposée : **2 clients et 1 serveur**.

---

## Déploiement

Le déploiement de l’application repose sur l’infrastructure suivante :

- Une première machine héberge :
  - Le binaire du serveur.
  - Le binaire du premier client.
- Une seconde machine héberge :
  - Le binaire du second client, se connectant au serveur distant.

Cette répartition permet de valider le fonctionnement du jeu dans un contexte réseau réel.

---

## Design

L’interface graphique, développée avec GTK, respecte les principes suivants :

- Interface simple, claire et intuitive.
- Représentation visuelle des bâtonnets restants.
- Sur la partie droite de l’interface cliente, une section dédiée à l’historique et au déroulement de la partie.
- Présence de :
  - Trois boutons permettant de retirer respectivement 1, 2 ou 3 bâtonnets.
  - Un bouton **Abandonner**, provoquant la fermeture de la connexion cliente et attribuant immédiatement la victoire à l’adversaire.

---

## Développement

Le développement est structuré de la manière suivante :

- Un **code serveur** à exécution unique, chargé de la logique de jeu, de la gestion des tours et des communications.
- Un **code client** intégrant une interface graphique GTK.
- Un **protocole applicatif** formellement défini et documenté (voir annexe 1).
- Gestion du code source via GitLab, en respectant un **workflow Git** comprenant :
  - Une branche `main`
  - Une branche `dev`
  - Une branche dédiée par développeur

---

## Livrables

Les livrables attendus pour ce projet sont :

- Un **binaire serveur** permettant d’héberger une partie.
- Un **binaire client** intégrant l’interface graphique et les fonctionnalités de jeu.

---

## Spécifications techniques allouées au projet

Le projet a mobilisé **4 personnes**, avec l’organisation suivante :

- 6 sessions de travail de 4 heures par personne, soit environ **24 heures**.
- Environ **1 heure supplémentaire par semaine**, portant le total à **31 heures** de travail.

Sur le plan matériel, le projet nécessite :

- **Deux machines physiques** :
  - Une machine capable d’exécuter le serveur et un client.
  - Une seconde machine permettant la connexion du second client.

Cette configuration garantit la validation complète de l’architecture client-serveur du projet.

## Architecture

Cette section décrit l’architecture globale du projet, tant sur le plan physique que logiciel. L’objectif est de garantir une communication fiable en temps réel entre les clients et le serveur, tout en assurant une gestion centralisée de la logique de jeu.

---

### Architecture physique

L’architecture repose sur une communication centralisée via un serveur unique, chargé de coordonner l’ensemble des échanges et du déroulement de la partie.

Les éléments matériels et logiques sont les suivants :

- **1 machine cliente Alpine Linux**
- **1 machine serveur Alpine Linux**
- **1 machine de management Alpine Linux**

Chaque joueur est représenté par une machine virtuelle Alpine Linux, nommée respectivement `client1` et `client2`.  
Le plateau de flûtes de champagne est modélisé par un serveur central fonctionnant sous Alpine Linux.

Ce serveur assure :
- La gestion complète du déroulement de la partie.
- Le traitement des requêtes envoyées par les clients.
- La synchronisation des données de jeu entre les deux joueurs.

---

### Architecture logicielle

Le développement de l’application est réalisé exclusivement en **langage C** et se décompose en deux programmes distincts :

- Un **programme client**, chargé de l’interaction avec le joueur et de l’affichage.
- Un **programme serveur**, responsable de la logique métier, de la gestion des tours et des communications réseau.

Pour les échanges de données, des **structures C** sont utilisées.  
Chaque structure correspond à un type de message précis du protocole applicatif.

Le mécanisme de communication repose sur :
- L’encapsulation des structures dans des buffers.
- L’envoi et la réception de ces buffers via le réseau à l’aide de sockets Linux.

> Remarque : aucune gestion des erreurs n’est implémentée dans cette version du projet, conformément aux choix techniques retenus.

---

## Déroulement d’une partie

Le déroulement d’une partie suit une séquence strictement définie et orchestrée par le serveur :

1. `client1` et `client2` envoient chacun une requête de connexion au serveur.
2. Le serveur valide les deux connexions.
3. Une fois les deux clients connectés, le serveur envoie un message aux joueurs indiquant le démarrage de la partie.
4. Le serveur sélectionne aléatoirement le joueur qui commence et notifie les deux clients.
5. Le joueur désigné envoie une requête au serveur pour retirer **entre une et trois flûtes**.
6. Le serveur :
   - Reçoit la requête.
   - Vérifie sa validité.
   - Met à jour l’état du plateau.
7. Le serveur envoie ensuite un message aux deux joueurs indiquant :
   - Le nombre de flûtes retirées par le joueur précédent.
   - Le nombre de flûtes restantes.
8. Le tour passe alors au second joueur, et le cycle se répète.

Lorsque la partie arrive à son terme :

- S’il ne reste plus qu’une seule flûte, le serveur annonce :
  - Le **gagnant** : le joueur ayant joué en dernier.
  - Le **perdant** : le joueur contraint de prendre la dernière flûte.
- Le serveur envoie un message de fin de partie aux deux clients.
- Le serveur ferme ensuite les connexions réseau.

> Dans le cadre d’un serveur destiné à fonctionner en continu, un script externe serait nécessaire pour relancer automatiquement le serveur après la fin d’une partie.

---

### Schéma d’architecture

Le diagramme ci-dessous illustre l’architecture globale et les échanges entre les différents composants du système :

![](images/diagramme.png)

---

## Annexe

### Annexe 1 - Tableau du protocole applicatif

| Sens de l'instruction | Type de message | Details                                                    | Data                              | Traitement une fois reçu                       | Renvoi                |
| --------------------- | --------------- | ---------------------------------------------------------- | --------------------------------- | ---------------------------------------------- | --------------------- |
| Client --> Serveur    | Hello           | Demande de connexion                                       | int id = 0                        | réceptionner la demande                        | Welcome               |
| Serveur --> Client    | Welcome         | Validation de connexion                                    | int id = 1<br>int playerId        | validation de la connexion<br>afficher message |                       |
| Serveur --> Client    | Stand_by        | Attente du second joueur                                   | int id = 2                        | afficher message                               |                       |
| Serveur --> Client    | Begin           | Start game                                                 | int id = 3<br>char nomJoueur\[8]  | afficher message<br>afficher nom du joueur     | Give_tour             |
| Serveur --> Client    | Give_tour       | Donne la permissions pour agir (son tour)                  | int id = 4<br>                    | afficher message<br>attendre input utilisateur | Move                  |
| Client --> Serveur    | Move            | retirer entre un et trois batonnets                        | int id = 5<br>int move            | soustraire le move au nombre total<br>         | MAJ                   |
| Serveur --> Client    | MAJ             | Etat du plateau et cbm de batonnets(s) à / ont été joué(s) | int id = 6<br>char plateau\[13]   | afficher message                               | Give_tour \|\| Finish |
| Serveur --> Client    | Finish          | Fin de la partie et annonce gagnant                        | int id = 7<br>char vainqueur\[25] | afficher message                               | Deco                  |
| Serveur --> Client    | Deco            | Deconnexion                                                | int id = 8                        | afficher message                               |                       |
| Client --> Serveur    | Give_up         | Abandon / Client déconnecte                                | int id = 9                        | déconnexion du client                          | Finish                |
