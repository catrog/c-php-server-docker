CC=gcc
CFLAGS=-Wall -Wextra -g
TARGET=server
SOURCES=server.c
MYSQL_FLAGS=-lmysqlclient

$(TARGET): $(SOURCES)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCES) $(MYSQL_FLAGS)

clean:
	rm -f $(TARGET) *.o server.log server.pid

run: $(TARGET)
	./$(TARGET)

test:
	curl -s http://localhost:8080/ | head -3

.PHONY: clean run test
