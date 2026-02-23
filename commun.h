/*
 * ============================================================================
 * COMMUN.H - Fonctions et structures partagées
 * ============================================================================
 * Contient toutes les définitions, structures et fonctions communes utilisées
 * par le serveur et le client.
 * ============================================================================
 */

#ifndef COMMUN_H
#define COMMUN_H
#define _XOPEN_SOURCE 700

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define TAILLE_MAX_RAND 10000000  // Taille maximale réduite pour tester
#define TAILLE_MAX_LRAND48 10000000 // Idem
#define PROCESSUS 5
#define OCR_PROCESSUS 1000 / PROCESSUS // 1000 Occurrences pour chaque valeur

typedef struct {
    long tableau_rand[TAILLE_MAX_RAND];
    long tableau_lrand48[TAILLE_MAX_LRAND48];
} MemoirePartagee;

union semun { 
    int val; 
    struct semid_ds *buf; 
    unsigned short *array; 
};

// Variables globales
static int id_memoire = -1;
static int id_sem = -1;

// Crée un sémaphore avec une clé unique basée sur 'type'
static inline int creer_semaphore(int val, char type) {
    key_t cle = ftok("/tmp", type);
    if (cle == -1) return -1;
    int sem = semget(cle, 1, IPC_CREAT | 0666);
    if (sem == -1) return -1;
    union semun arg;
    arg.val = val;
    semctl(sem, 0, SETVAL, arg);
    return sem;
}

// P() = prendre le sémaphore (attendre si occupé)
static inline void P(int sem) { 
    struct sembuf op = {0, -1, 0}; 
    semop(sem, &op, 1); 
}

// V() = libérer le sémaphore
static inline void V(int sem) { 
    struct sembuf op = {0, 1, 0}; 
    semop(sem, &op, 1); 
}

// Crée et initialise la mémoire partagée
static inline MemoirePartagee* creer_memoire(char type) {
    key_t cle = ftok("/tmp", type);
    if (cle == -1) return NULL;
    id_memoire = shmget(cle, sizeof(MemoirePartagee), IPC_CREAT | 0666);
    if (id_memoire == -1) return NULL;
    MemoirePartagee *mem = (MemoirePartagee *)shmat(id_memoire, NULL, 0);
    if (mem == (void *)-1) return NULL;
    memset(mem, 0, sizeof(MemoirePartagee));
    return mem;
}

static inline void detacher_memoire(MemoirePartagee *mem) { 
    if (mem != NULL && mem != (void *)-1) shmdt(mem); 
}

static inline void detruire_memoire() { 
    if (id_memoire != -1) shmctl(id_memoire, IPC_RMID, NULL); 
}

static inline void detruire_semaphore(int sem) { 
    if (sem != -1) semctl(sem, 0, IPC_RMID, 0); 
}

// Nettoie les ressources IPC restantes (évite les conflits)
static inline void nettoyer_ressources_ipc(char type_mem, char type_sem) {
    key_t cle_mem = ftok("/tmp", type_mem);
    if (cle_mem != -1) {
        int id = shmget(cle_mem, sizeof(MemoirePartagee), 0);
        if (id != -1) shmctl(id, IPC_RMID, NULL);
    }
    key_t cle_sem = ftok("/tmp", type_sem);
    if (cle_sem != -1) {
        int sem = semget(cle_sem, 1, 0);
        if (sem != -1) semctl(sem, 0, IPC_RMID, 0);
    }
}

// Chaque processus génère des valeurs rand() et les stocke
static inline void generer_rand_local(MemoirePartagee *mem, int sem, int num) {
    printf("  [Proc #%d] Génération rand()...\n", num);
    srand(time(NULL) ^ getpid() ^ (num * 12345));
    long total = (long)TAILLE_MAX_RAND * OCR_PROCESSUS;
    for (long i = 0; i < total; i++) {
        int val = rand() % TAILLE_MAX_RAND;
        P(sem); 
        mem->tableau_rand[val]++;
        V(sem);
    }
    printf("  [Proc #%d] rand() terminé\n", num);
}

// Idem pour lrand48()
static inline void generer_lrand48_local(MemoirePartagee *mem, int sem, int num) {
    printf("  [Proc #%d] Génération lrand48()...\n", num);
    srand48(time(NULL) ^ getpid() ^ (num * 67890));
    long total = (long)TAILLE_MAX_LRAND48 * OCR_PROCESSUS;
    for (long i = 0; i < total; i++) {
        long val = lrand48() % TAILLE_MAX_LRAND48;
        P(sem);
        mem->tableau_lrand48[val]++;
        V(sem);
    }
    printf("  [Proc #%d] lrand48() terminé\n", num);
}

#endif