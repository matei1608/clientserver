CC = g++
CFLAGS = -Wall -g

all: server subscriber

server: server.cpp prototcp.h
	$(CC) $(CFLAGS) server.cpp prototcp.cpp -o server

subscriber: subscriber.cpp prototcp.h
	$(CC) $(CFLAGS) subscriber.cpp prototcp.cpp -o subscriber

clean:
	rm -f server subscriber
