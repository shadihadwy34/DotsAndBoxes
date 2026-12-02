CC     = gcc
CFLAGS = -Wall -Wextra -g -pthread

COMMON = board.o input.o game.o
GAME   = main.o bot.o strategy.o $(COMMON)
SERVER = server.o $(COMMON)
CLIENT = client.o

all: dotsandboxes dbserver dbclient

dotsandboxes: $(GAME)
	$(CC) $(CFLAGS) -o $@ $(GAME)

dbserver: $(SERVER)
	$(CC) $(CFLAGS) -o $@ $(SERVER)

dbclient: $(CLIENT)
	$(CC) $(CFLAGS) -o $@ $(CLIENT)

%.o: %.c board.h input.h game.h bot.h strategy.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o dotsandboxes dbserver dbclient

.PHONY: all clean
