CC = gcc
TARGET = sed_simplified.exe
SOURCES = main.c operations.c

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(SOURCES) operations.h
	$(CC) -Wall -Wextra -std=c11 $(SOURCES) -o $(TARGET)

clean:
	powershell -NoProfile -Command "Remove-Item -Force -ErrorAction SilentlyContinue '$(TARGET)', '*.o'"

test: all
	powershell -NoProfile -ExecutionPolicy Bypass -File tests.ps1