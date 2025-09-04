CC=gcc
CFLAGS=-Wall -Wextra
TARGET=server
SOURCES=server.c

$(TARGET): $(SOURCES)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCES)

clean:
	rm -f $(TARGET) server.log server.pid

run: $(TARGET)
	./run.sh restart

test:
	./run.sh test

.PHONY: clean run test
