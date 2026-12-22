server_project: server_project.c client.c
	gcc -g -Wall -o server_project server_project.c client client.c

clean:
	rm -f server_project client

.PHONY: default clean
