TARGET = rgbw_test

CC ?= gcc
CFLAGS = -std=c99 -Wall -Wextra -O2
INCLUDES = -I.

SRCS = main.c \
       rgbw_driver.c \
       i2c_stub.c

OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	@echo "Linking $@"
	$(CC) $(CFLAGS) $(INCLUDES) -o $(TARGET) $(OBJS)
	@echo "Build complete. Run ./$(TARGET) to test."

%.o: %.c
	@echo "Compiling $<"
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	@echo "Cleaning up..."
	rm -f $(OBJS) $(TARGET)

rebuild: clean all

.PHONY: all clean rebuild