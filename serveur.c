/* ============================================================================
 * SERVEUR - Projet IPC + Sockets
 * ============================================================================
 * Ce projet compare la qualité de distribution de rand() et lrand48() sur
 * deux machines. Le serveur génère des valeurs aléatoires avec plusieurs
 * processus (IPC: mémoire partagée + sémaphores), reçoit les résultats 
 * du client via socket TCP, puis fusionne et compare les distributions.
 * 
 * Compilation : gcc -o serveur serveur.c -std=c99
 * Usage : ./serveur 8080
 * ============================================================================
 */

#include "commun.h"

typedef struct {
    long max_occurrences;
    long min_occurrences;
    long hauteur;
} Hauteur;

// Crée le serveur TCP
int creer_serveur(int port) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) return -1;
    int opt = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) { 
        close(sock); 
        return -1; 
    }
    if (listen(sock, 1) < 0) { 
        close(sock); 
        return -1; 
    }
    printf("[SERVEUR] Écoute sur port %d\n", port);
    return sock;
}

int accepter_client(int sock) { 
    struct sockaddr_in addr; 
    socklen_t len = sizeof(addr); 
    int client = accept(sock, (struct sockaddr *)&addr, &len); 
    if (client >= 0) printf("[SERVEUR] Client connecté\n"); 
    return client; 
}

// Réception d'un tableau complet par socket
int recevoir_tableau(int sock, long *tab, size_t taille) {
    size_t total = 0, bytes = taille * sizeof(long);
    char *ptr = (char *)tab;
    while (total < bytes) {
        ssize_t recu = recv(sock, ptr + total, bytes - total, 0);
        if (recu <= 0) return -1;
        total += recu;
    }
    return 0;
}

// Calcule la hauteur (max - min) du tableau
void calculer_hauteur(long *tab, size_t taille, Hauteur *h) {
    h->max_occurrences = tab[0]; 
    h->min_occurrences = tab[0];
    for (size_t i = 1; i < taille; i++) {
        if (tab[i] > h->max_occurrences) h->max_occurrences = tab[i];
        if (tab[i] < h->min_occurrences) h->min_occurrences = tab[i];
    }
    h->hauteur = h->max_occurrences - h->min_occurrences;
}

void afficher_hauteur(const char *nom, Hauteur *h) {
    printf("\n=== %s ===\n", nom);
    printf("  Max: %ld, Min: %ld\n", h->max_occurrences, h->min_occurrences);
    printf("  HAUTEUR: %ld\n", h->hauteur);
}

// Compare les deux générateurs (plus petite hauteur = meilleure uniformité)
void comparer_generateurs(Hauteur *h1, Hauteur *h2) {
    printf("\n=== COMPARAISON ===\n");
    printf("  rand()    : %ld\n", h1->hauteur);
    printf("  lrand48() : %ld\n", h2->hauteur);
    if (h1->hauteur < h2->hauteur) 
        printf("VAINQUEUR: rand() (hauteur: %ld)\n", h1->hauteur);
    else if (h2->hauteur < h1->hauteur) 
        printf("VAINQUEUR: lrand48() (hauteur: %ld)\n", h2->hauteur);
    else 
        printf("ÉGALITÉ (hauteur: %ld)\n", h1->hauteur);
}

void mode_serveur(int port) {
    printf("\n=== MODE SERVEUR ===\n");
    
    // Nettoyage des IPC résiduels
    nettoyer_ressources_ipc('A', 'X');
    
    // Création mémoire partagée et sémaphore
    MemoirePartagee *mem = creer_memoire('A');
    if (!mem) return;
    id_sem = creer_semaphore(1, 'X');
    if (id_sem == -1) { 
        detacher_memoire(mem); 
        detruire_memoire(); 
        return; 
    }

    // Lancement des processus (5 pour rand, 5 pour lrand48)
    pid_t pids[PROCESSUS * 2];
    for (int i = 0; i < PROCESSUS; i++) {
        pids[i] = fork();
        if (pids[i] == 0) { 
            generer_rand_local(mem, id_sem, i + 1); 
            exit(0); 
        }
    }
    for (int i = 0; i < PROCESSUS; i++) {
        pids[PROCESSUS + i] = fork();
        if (pids[PROCESSUS + i] == 0) { 
            generer_lrand48_local(mem, id_sem, i + 1); 
            exit(0); 
        }
    }
    
    // Attente de tous les processus
    for (int i = 0; i < PROCESSUS * 2; i++) 
        waitpid(pids[i], NULL, 0);

    printf("\n[SERVEUR] Génération locale terminée\n");
    
    // Création socket et attente client
    int srv = creer_serveur(port);
    if (srv < 0) { 
        detacher_memoire(mem); 
        detruire_memoire(); 
        detruire_semaphore(id_sem); 
        return; 
    }
    int cli = accepter_client(srv);
    if (cli < 0) { 
        close(srv); 
        detacher_memoire(mem); 
        detruire_memoire(); 
        detruire_semaphore(id_sem); 
        return; 
    }

    // Réception des tableaux du client
    long *tab_rand_cli = malloc(TAILLE_MAX_RAND * sizeof(long));
    long *tab_lrand_cli = malloc(TAILLE_MAX_LRAND48 * sizeof(long));

    printf("[SERVEUR] Réception des tableaux du client\n");
    recevoir_tableau(cli, tab_rand_cli, TAILLE_MAX_RAND);
    recevoir_tableau(cli, tab_lrand_cli, TAILLE_MAX_LRAND48);

    // Fusion : on additionne les tableaux des deux machines
    printf("[SERVEUR] Fusion des données\n");
    for (size_t i = 0; i < TAILLE_MAX_RAND; i++) 
        mem->tableau_rand[i] += tab_rand_cli[i];
    for (size_t i = 0; i < TAILLE_MAX_LRAND48; i++) 
        mem->tableau_lrand48[i] += tab_lrand_cli[i];

    // Calcul et affichage des résultats
    Hauteur h1, h2;
    calculer_hauteur(mem->tableau_rand, TAILLE_MAX_RAND, &h1);
    calculer_hauteur(mem->tableau_lrand48, TAILLE_MAX_LRAND48, &h2);

    afficher_hauteur("rand()", &h1);
    afficher_hauteur("lrand48()", &h2);
    comparer_generateurs(&h1, &h2);

    // Nettoyage
    free(tab_rand_cli); 
    free(tab_lrand_cli);
    close(cli); 
    close(srv);
    detacher_memoire(mem); 
    detruire_memoire(); 
    detruire_semaphore(id_sem);
}

void afficher_usage(const char *prog) { 
    printf("Usage: %s <port>\n", prog); 
}

int main(int argc, char *argv[]) {
    if (argc != 2) { 
        afficher_usage(argv[0]); 
        return 1; 
    }
    int port = atoi(argv[1]); 
    if (port <= 0 || port > 65535) { 
        fprintf(stderr, "Port invalide\n"); 
        return 1; 
    }
    mode_serveur(port);
    return 0;
}