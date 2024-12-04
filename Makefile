

CC = g++
CFLAGS = -Wall -Wextra -O2

all:
	$(CC) $(CFLAGS) node.cpp segment.cpp socket.cpp segment_handler.cpp -o node

clean:
	rm -f node


# g++ -Wall -Wextra -O2 node.cpp segment.cpp socket.cpp segment_handler.cpp -o node