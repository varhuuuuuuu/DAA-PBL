CC = clang
CFLAGS = -O2 -Wall -Wextra -std=c11
LDFLAGS = -lm -lpthread

all: algonoir daa_cli

algonoir: server.c daa_data.h
	$(CC) $(CFLAGS) server.c -o algonoir $(LDFLAGS)

daa_cli: daa_cli.c
	$(CC) $(CFLAGS) daa_cli.c -o daa_cli -lm

clean:
	rm -f algonoir daa_cli
