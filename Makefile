CC = gcc
CFLAGS = -Wall 
port =1212
LDFLAGS = -lncurses
addr = ::1
mode=1
freq=10000
bomb_time=3
grid_w=31
grid_h=13

all : clean ser cli

serveur : ser
	./ser $(port) $(freq) $(bomb_time) $(grid_w) $(grid_h)

client : cli
	./cli $(addr) $(port) $(mode) 

	
ser: server.o gestionJeuServer.o convert.o datagramme.o sendrecv.o joueur.o bomb.o utiles.o
	$(CC) $(CFLAGS) -o ser server.o gestionJeuServer.o convert.o datagramme.o sendrecv.o joueur.o bomb.o utiles.o 

cli: client.o gestionJeuClient.o datagramme.o sendrecv.o
	$(CC) $(CFLAGS) -o cli client.o gestionJeuClient.o datagramme.o sendrecv.o $(LDFLAGS)

server.o: server.c server.h gestionJeuServer.h convert.h datagramme.h sendrecv.h
	$(CC) $(CFLAGS) -c server.c

gestionJeuServer.o: gestionJeuServer.c gestionJeuServer.h sendrecv.h
	$(CC) $(CFLAGS) -c gestionJeuServer.c

convert.o: convert.c convert.h
	$(CC) $(CFLAGS) -c convert.c

client.o: client.c client.h convert.h gestionJeuClient.h datagramme.h
	$(CC) $(CFLAGS) -c client.c

gestionJeuClient.o: gestionJeuClient.c gestionJeuClient.h sendrecv.h
	$(CC) $(CFLAGS) -c gestionJeuClient.c

datagramme.o: datagramme.c datagramme.h 
	$(CC) $(CFLAGS) -c datagramme.c

sendrecv.o: sendrecv.c sendrecv.h
	$(CC) $(CFLAGS) -c sendrecv.c

board.o: board.c board.h
	$(CC) $(CFLAGS) -c board.c

joueur.o: joueur.c joueur.h
	$(CC) $(CFLAGS) -c joueur.c

bomb.o: bomb.c bomb.h
	$(CC) $(CFLAGS) -c bomb.c

utiles.o : utiles.h 
	$(CC) $(CFLAGS) -c utiles.c


clean:
	rm -rf ser cli prog *.o