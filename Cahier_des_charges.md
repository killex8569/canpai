# Cahier des charges

## Règles du jeu
- Le jeu → Deux joueurs se partagent un plateau de flûtes de champagne.  
Jeu : Nous avons un nombre **X** de flûtes de champagne, chaque joueur, à tour de rôle, décide de boire entre 1 et 3 coupes de champagne. Le joueur qui prend la dernière coupe de champagne perd la partie.

Le joueur qui commence est sélectionné au hasard.

# Technique

## Principe
Communication via un serveur central en temps réel.

Chaque joueur est représenté par une machine virtuelle Alpine Linux, nommée `client1` et `client2`.  
Le plateau de flûtes de champagne est représenté par un serveur central sous Alpine Linux.  
Ce dernier assurera le déroulement de la partie ainsi que la gestion et le traitement des requêtes et des données.

Aucune gestion des erreurs.

## Rédaction du code
Le programme sera développé en C : un programme pour le client et un programme pour le serveur.

Pour le transfert des données, nous utiliserons des structures C, chacune définissant un type de message.  
Ces messages seront transmis via des buffers, puis envoyés sur le réseau.

## Déroulement d’une partie (Technique)
`client1` et `client2` envoient une requête de connexion au serveur. Ce dernier valide chacune des deux connexions et envoie un message aux deux clients pour leur indiquer que la partie commence.

Une fois la partie lancée, le serveur sélectionne aléatoirement un joueur pour commencer et le notifie.

Le joueur 1 envoie une requête pour retirer entre une et trois flûtes.

Le serveur reçoit la requête, la traite, puis envoie un message aux deux joueurs pour leur indiquer le nombre de flûtes prises par le joueur précédent ainsi que le nombre de flûtes restantes.

Puis le tour passe au second joueur.

Lorsqu’il ne reste plus qu’une seule flûte, le serveur envoie un message aux deux joueurs pour annoncer :
- le gagnant (le joueur qui a joué en dernier)
- le perdant (celui qui doit prendre la dernière)

Le serveur annonce la fin de la partie et coupe la connexion. (Voir énoncé pour précisions)

## Infrastructure
Réseau : `172.16.95.0/24`

- 2 clients Alpine
- 1 serveur Alpine
- 1 machine de management Alpine

## Description

## Fonctionnalités à développer
Définir les messages à envoyer (type, contenu) :
- Hello
