# Cahier des charges
## Règles du jeu
- Le jeu --> Deux joueurs se partage un plateau de flûte de champagne.
Jeu : Nous avons un nombre X de flûte de champagne, chaque joueur tour à tour décide de boire entre 1 et 3 coupe de champagne. Le joueur qui prend la dernière coupe de champagne.

Le joueur qui commence est séléctionner au hasard

# Technique
## Principe
Communcation via serveur central en temps reel

Chaque joueur est représenté par une machine virtuelle Alpine Linux qui serveur appeler client1 et client2. Le plateau de flûte de champagne est représenter par u nserveur central sous alpine linux. Ce dernier assurera le déroulement de la partie et la gestion/traitement des requêtes et des données.

AUNCUNE GESTION DES ERREURS.

## Rédaction du code

Le programme sera en C, un programme C, pour le client, un programme pour le serveur.

Pour le transfère de donnée, nous allons utiliser des strucutre C chacune définissant un type de message.
Ces messages seront transmit via des buffer, qui seront ensuite envoyer sur le réseau.

## Déroulement d'une partie (Technique)

Client1 et client2 envoie une requête de connexion au serveur, ce dernier valide la chacune des deux connexions et il envoie un message au deux client pour leurs indiquer que la partie commence.

Une fois la partie commencer, Le serveur séléctionne aléatoirement un joueur pour commencer, il préviens ensuite de qui commence.

Le joueur 1 envoie une requête pour enlever entre une et trois flûtes.

Le serveur reçoit la requête et la traite, puis il envoie un message au deux joueurs pour leurs indiquer le nombre de flûte pris par le joueur précédent, et aussi pour le nb de flûte restante.

On passe au second joueur ...

Lorsqu'il ne reste plus qu'une seul flûte, le serveur envoie un message au deux joueur pour annoncer le gagnant (le joueur qui à joué en dernier) le perdant (celui qui doit prendre la dernière).

Le serveur annonce la fin de la partie et coupe la connexion. ??? (voir énoncer)


## Infra

Réseau : 172.16.95.0/24

2 client alpine
1 serveur alpine
1 management alpine


## Description



## Les fonctionnalité (à dev)

Définir les messages que l'on vas envoyer (Type, contenue) : 
- Hello
- 