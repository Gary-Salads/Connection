default: server_project client

server_project: server_project.c 
	gcc -g -Wall -o server_project server_project.c

client: client.c
	gcc -g -Wall -o client client.c

clean:
	rm -f server_project client

.PHONY: default clean
