CC = gcc
CFLAGS = -Wall -Wextra -std=c99
LDFLAGS = -lncurses

build : clean prog

run : prog
	./prog

board.o : board.h
	$(CC) $(CFLAGS) -c board.c

joueur.o : joueur.h
	$(CC) $(CFLAGS) -c joueur.c

prog: Main.o board.o joueur.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

.PHONY: clean

clean:
	rm -f prog *.o
