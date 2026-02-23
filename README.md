# Projet IPC + Sockets - Comparaison des générateurs rand() et lrand48()

## 👥 Auteurs
- Baouche Mohamed Djaouad  

---

## 🎯 Objectif

Ce projet a pour objectif d’analyser et de comparer le comportement de deux générateurs pseudo-aléatoires en langage C :

- `rand()`
- `lrand48()`

L’étude repose sur une **architecture client–serveur distribuée** utilisant :

- Multi-processus via `fork()`
- Mémoire partagée (`shm`) pour stocker les résultats
- Sémaphores pour la synchronisation
- Sockets TCP pour la communication réseau entre client et serveur

L’objectif final est de comparer la **distribution et l’uniformité** des nombres générés par ces deux fonctions.

---

## 🌟 Caractéristiques principales

### Architecture distribuée
- Serveur et client séparés
- Communication réseau via sockets TCP
- Support d’un ou plusieurs clients simultanés
- Possibilité d’exécuter sur plusieurs machines via SSH

### Multi-processus
- Création de plusieurs processus (5 pour `rand()` et 5 pour `lrand48()`)
- Chaque processus effectue ses propres tirages aléatoires
- Calculs indépendants pour de meilleures performances

### Génération aléatoire
- Support de `rand()` et `lrand48()`
- Le nombre d’occurrences par valeur est paramétrable via la constante `OCR_PROCESSUS`
- Chaque processus remplit ses tableaux avec `OCR_PROCESSUS` occurrences par valeur

### Mémoire partagée et synchronisation
- Les tableaux de résultats sont stockés dans la mémoire partagée
- Sémaphores utilisés pour protéger les accès concurrents
- Les tableaux générés localement sont fusionnés en toute sécurité entre client et serveur

### Analyse statistique
- Calcul du **minimum**, **maximum** et **hauteur** (`max - min`) pour chaque générateur
- Comparaison de l’uniformité entre `rand()` et `lrand48()`
- Fusion sécurisée des résultats du serveur et des clients

---

## 📋 Prérequis

- Système Linux / Unix  
- Compilateur GCC  
- Support des fonctionnalités suivantes :  
  - `fork()`  
  - `shmget()`, `shmat()`, `shmdt()`, `shmctl()`  
  - `semget()`, `semctl()`, `semop()`  
  - Sockets TCP (`socket()`, `bind()`, `listen()`, `accept()`, `connect()`)

---

## 🛠️ Installation et compilation

1. Cloner le projet :

```bash
git clone https://www-apps.univ-lehavre.fr/forge/systeme2/projetsysteme.git
cd projetsysteme

    Compiler avec le Makefile :

make

    Les exécutables générés sont : client et serveur.

    Nettoyer la compilation :

make clean

💻 Utilisation
Lancer le serveur

Dans un terminal :

./serveur <port>

Exemple :

./serveur 8080

    Le serveur crée les processus pour générer les nombres aléatoires

    Attend les connexions des clients

    Fusionne les résultats reçus

    Affiche les statistiques finales

Lancer un client

Dans un autre terminal :

./client <ip_serveur> <port>

Exemple :

./client 127.0.0.1 8080

    Le client génère ses propres tableaux aléatoires

    Les envoie au serveur pour fusion et comparaison

⚙️ Paramétrage

Les principaux paramètres se trouvent dans commun.h :

#define TAILLE_MAX_RAND 10000000      // Taille du tableau pour rand()
#define TAILLE_MAX_LRAND48 10000000   // Taille du tableau pour lrand48()
#define PROCESSUS 5                // Nombre de processus par type

Pour obtenir exactement 1000 occurrences par valeur, il suffit de régler :

#define OCR_PROCESSUS 1000 / PROCESSUS

🗂️ Structure du projet

├── commun.h          # Fonctions et structures communes
├── serveur.c         # Serveur : gestion des clients et fusion des résultats
├── client.c          # Client : génération et envoi des tableaux
├── Makefile          # Compilation automatique
└── README.md         # Documentation du projet

📈 Fonctionnement
Serveur

    Création des processus pour générer localement des nombres aléatoires

    Initialisation de la mémoire partagée et des sémaphores

    Attente de la connexion d’un client

    Réception des tableaux du client

    Fusion des tableaux

    Calcul et affichage des statistiques (min, max, hauteur)

    Nettoyage des ressources

Client

    Création des processus pour générer des nombres aléatoires

    Initialisation de la mémoire partagée et des sémaphores

    Connexion au serveur

    Envoi des tableaux

    Nettoyage des ressources

🔧 Exemples d’exécution

Serveur

./serveur 8080

Client

./client 127.0.0.1 8080

🏆 Objectifs pédagogiques atteints

    Comparaison de rand() et lrand48()

    Programmation multi-processus

    Utilisation de la mémoire partagée et sémaphores

    Communication réseau avec sockets TCP

    Fusion sécurisée des résultats

    Analyse statistique de la distribution