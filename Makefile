CC = gcc
FLAGS = -Wall -g -o

default: server_project

server_project: server_project.c client.c
	$(CC) $(FLAGS) server_project server_project.c client client.c

clean:
	rm -f server_project client

.PHONY: default clean
