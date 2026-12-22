CC = gcc
FLAGS = -Wall -g -o

client: client.c
	$(CC) $(FLAGS) client client.c
