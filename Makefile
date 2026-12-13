
CC = gcc

CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2

TARGET = eker

SOURCES = eker.c magic-ui.c magic-video.c magic-input.c

all: $(TARGET)

$(TARGET): $(SOURCES) magic-ui.h
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all run clean

