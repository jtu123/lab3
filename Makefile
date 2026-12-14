CC = gcc
CFLAGS = -std=gnu11 -Wall -Wextra -g
PROGRAMS = 02/sum 03/buffer 04/turn 05/echo_server 05/echo_client \
           07/web 07/hello 08/hello_gtk 09/editor

.PHONY: all chat clean
all: $(PROGRAMS) chat

02/sum 03/buffer 04/turn: %: %.c
	$(CC) $(CFLAGS) $< -o $@ -pthread

05/echo_server 05/echo_client 07/web 07/hello: %: %.c
	$(CC) $(CFLAGS) $< -o $@

08/hello_gtk 09/editor: %: %.c
	$(CC) $(CFLAGS) $< -o $@ $(shell pkg-config --cflags --libs gtk4)

chat:
	$(MAKE) -C 06

clean:
	$(RM) $(PROGRAMS)
	$(MAKE) -C 06 clean
