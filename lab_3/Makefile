CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -O2 -pthread

TARGET = lab3

SOURCES = main.c quicksort.c thread_pool.c
OBJECTS = $(SOURCES:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

main.o: main.c quicksort.h
quicksort.o: quicksort.c quicksort.h thread_pool.h
thread_pool.o: thread_pool.c thread_pool.h

clean:
	rm -f $(OBJECTS) $(TARGET)

.PHONY: all clean