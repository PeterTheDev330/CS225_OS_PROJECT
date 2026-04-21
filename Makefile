CC = gcc
CFLAGS = -Wall -Wextra -g

SRCS = main.c process.c scheduling.c memory.c logger.c deadlock.c globals.c
OBJS = $(SRCS:.c=.o)
TARGET = serc_os

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)