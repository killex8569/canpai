CC ?= cc
CFLAGS ?= -Wall -Wextra -O2

SERVER := server
CLIENT := client

.PHONY: all server client run-server run-client clean

all: $(SERVER) $(CLIENT)

server: server.o
	$(CC) $(CFLAGS) -o $@ $^

client: client.o
	$(CC) $(CFLAGS) -o $@ $^

server.o: server.c protocol.h
client.o: client.c protocol.h

run-server: server
	./$(SERVER)

run-client: client
	./$(CLIENT)

clean:
	rm -f $(SERVER) $(CLIENT) *.o
