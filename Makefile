CC = gcc
CFLAGS = -Wall -Wextra -O2

mysh: mysh.c
	$(CC) $(CFLAGS) mysh.c -o mysh

clean:
	rm -f mysh

.PHONY: clean
