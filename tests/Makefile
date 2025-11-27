# Makefile for exception handling test

CC = gcc
CFLAGS = -Wall -Wextra -g -I..
LDFLAGS = -lpthread

# Source files
SRCS = exception.c
# Object files
OBJS = $(SRCS:.c=.o)
# Executable name
TARGET = exception_test

# Exception module source files
EXCEPTION_SRCS = ../exception/exception.c
EXCEPTION_OBJS = $(EXCEPTION_SRCS:.c=.o)

# Atomic module source files
ATOMIC_SRCS = ../atomic/atomic.c
ATOMIC_OBJS = $(ATOMIC_SRCS:.c=.o)

# Random module source files
RANDOM_SRCS = ../random/random.c
RANDOM_OBJS = $(RANDOM_SRCS:.c=.o)

# Once module source files
ONCE_SRCS = ../once/once.c
ONCE_OBJS = $(ONCE_SRCS:.c=.o)

# Debug-trap module source files
DEBUG_TRAP_SRCS = ../debug-trap/debug-trap.c
DEBUG_TRAP_OBJS = $(DEBUG_TRAP_SRCS:.c=.o)

# Clock module source files
CLOCK_SRCS = ../clock/clock.c
CLOCK_OBJS = $(CLOCK_SRCS:.c=.o)

# All object files
ALL_OBJS = $(OBJS) $(EXCEPTION_OBJS) $(ATOMIC_OBJS) $(RANDOM_OBJS) $(ONCE_OBJS) $(DEBUG_TRAP_OBJS) $(CLOCK_OBJS)

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(ALL_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(ALL_OBJS) $(TARGET)
