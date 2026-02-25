# Makefile for HALShell

CC      = gcc
CFLAGS  = -Wall -Wextra -g
TARGET  = halshell
SRCS    = main.c input.c parser.c executor.c builtins.c signals.c history.c
OBJS    = $(SRCS:.c=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c halshell.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)
