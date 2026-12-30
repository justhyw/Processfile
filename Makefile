CC = gcc
CFLAGS = -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g

all: server client

server: server.c net.c request.c net.h
	$(CC) $(CFLAGS) server.c net.c request.c -o server

client: client.c net.c net.h
	$(CC) $(CFLAGS) client.c net.c -o client

clean:
	rm -f server client

.PHONY: all clean
