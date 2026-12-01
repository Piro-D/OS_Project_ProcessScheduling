CC = gcc
CFLAGS = -Wall -Wextra -g
SRC = main.c $(wildcard processes/*.c) $(wildcard scheduler/*.c)
HEADERS = $(wildcard processes/*.h) $(wildcard scheduler/*.h)

TARGET = OS_Project

$(TARGET): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: clean