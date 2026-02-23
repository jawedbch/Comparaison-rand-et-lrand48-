# ============================================================================
# Makefile pour projet IPC + Sockets
# ============================================================================
CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -O2
LDFLAGS = -lm

# Sources et exécutables
SRC_CLIENT = client.c
SRC_SERVEUR = serveur.c
INCLUDE = commun.h

BIN_CLIENT = client
BIN_SERVEUR = serveur

# ============================================================================

all: $(BIN_CLIENT) $(BIN_SERVEUR)

# Compilation client
$(BIN_CLIENT): $(SRC_CLIENT) $(INCLUDE)
	$(CC) $(CFLAGS) -o $@ $(SRC_CLIENT) $(LDFLAGS)

# Compilation serveur
$(BIN_SERVEUR): $(SRC_SERVEUR) $(INCLUDE)
	$(CC) $(CFLAGS) -o $@ $(SRC_SERVEUR) $(LDFLAGS)

# Nettoyage des fichiers compilés
clean:
	rm -f $(BIN_CLIENT) $(BIN_SERVEUR) *.o

.PHONY: all clean
