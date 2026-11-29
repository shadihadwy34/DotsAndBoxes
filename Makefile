CC     = gcc
CFLAGS = -Wall -Wextra -g

OBJS   = main.o board.o input.o game.o bot.o strategy.o
TARGET = dotsandboxes

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c board.h input.h game.h bot.h strategy.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f $(OBJS) $(TARGET)
