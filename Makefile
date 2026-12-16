CC = gcc
CFLAGS = -Wall -Wextra -std=c11
TARGET = sed_simplified
SOURCES = main.c operations.c

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(SOURCES) operations.h
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

clean:
	rm -f $(TARGET) *.o

test: all
	bash tests.sh