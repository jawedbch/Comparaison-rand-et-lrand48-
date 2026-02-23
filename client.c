/* ============================================================================
 * CLIENT - Projet IPC + Sockets
 * ============================================================================
 * Le client génère des valeurs aléatoires avec plusieurs processus (IPC),
 * puis se connecte au serveur pour lui envoyer ses tableaux. Le serveur
 * fera ensuite la fusion et la comparaison finale.
 * 
 * Compilation : gcc -o client client.c -std=c99
 * Usage : ./client 127.0.0.1 8080
 * ============================================================================
 */

#include "commun.h"

// Connexion au serveur TCP
int connecter_serveur(const char *ip, int port) { 
    int sock = socket(AF_INET, SOCK_STREAM, 0); 
    if (sock < 0) return -1; 
    struct sockaddr_in addr; 
    memset(&addr, 0, sizeof(addr)); 
    addr.sin_family = AF_INET; 
    addr.sin_port = htons(port); 
    if (inet_pton(AF_INET, ip, &addr.sin_addr) <= 0) { 
        close(sock); 
        return -1; 
    } 
    printf("[CLIENT] Connexion à %s:%d\n", ip, port); 
    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) { 
        close(sock); 
        return -1; 
    } 
    printf("[CLIENT] Connecté\n"); 
    return sock; 
}

// Envoi d'un tableau complet par socket
int envoyer_tableau(int sock, long *tab, size_t taille) { 
    size_t total = 0, bytes = taille * sizeof(long); 
    char *ptr = (char *)tab; 
    while (total < bytes) { 
        ssize_t sent = send(sock, ptr + total, bytes - total, 0); 
        if (sent <= 0) return -1; 
        total += sent; 
    } 
    return 0; 
}

void mode_client(const char *ip, int port) {
    printf("\n=== MODE CLIENT ===\n");
    
    // Nettoyage des IPC résiduels (clés différentes du serveur)
    nettoyer_ressources_ipc('B', 'Y');
    
    // Création mémoire partagée et sémaphore
    MemoirePartagee *mem = creer_memoire('B');
    if (!mem) return;
    id_sem = creer_semaphore(1, 'Y');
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

    printf("\n[CLIENT] Génération locale terminée\n");
    
    // Connexion au serveur
    int sock = connecter_serveur(ip, port);
    if (sock < 0) { 
        detacher_memoire(mem); 
        detruire_memoire(); 
        detruire_semaphore(id_sem); 
        return; 
    }

    // Envoi des tableaux au serveur
    printf("[CLIENT] Envoi des tableaux au serveur\n");
    envoyer_tableau(sock, mem->tableau_rand, TAILLE_MAX_RAND);
    envoyer_tableau(sock, mem->tableau_lrand48, TAILLE_MAX_LRAND48);

    printf("\n[CLIENT] Envoi terminé\n");
    
    // Nettoyage
    close(sock); 
    detacher_memoire(mem); 
    detruire_memoire(); 
    detruire_semaphore(id_sem);
}

void afficher_usage(const char *prog) { 
    printf("Usage: %s <ip> <port>\n", prog); 
}

int main(int argc, char *argv[]) { 
    if (argc != 3) { 
        afficher_usage(argv[0]); 
        return 1; 
    } 
    mode_client(argv[1], atoi(argv[2])); 
    return 0; 
}
