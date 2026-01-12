CC = gcc
# CFLAGS : Options de compilation (+ demande à pkg-config les chemins des .h de GTK)
CFLAGS = -Wall -Wextra -O2 $(shell pkg-config --cflags gtk+-3.0)

# LDFLAGS : Options pour l'éditeur de liens (+ demande à pkg-config les fichiers .so de GTK)
LDFLAGS = $(shell pkg-config --libs gtk+-3.0)

# Liste de tes fichiers objets pour le client
OBJ_CLIENT = client.o game_state.o ui_callbacks.o network.o
OBJ_SERVER = server.o

all: server client

server: $(OBJ_SERVER)
	$(CC) $(CFLAGS) -o server $(OBJ_SERVER)

# Attention : $(LDFLAGS) doit souvent être à la FIN de la commande pour le client
client: $(OBJ_CLIENT)
	$(CC) $(CFLAGS) -o client $(OBJ_CLIENT) $(LDFLAGS)

# Règle générique pour compiler les .c en .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o server client