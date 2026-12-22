#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#define PORTNUM 9000 

int main(){

	char server_message[256] = "Greeting welcome to Tayler and Michael'sserver!";

	//create a socket
	int server_socket;
	server_socket = socket(AF_INET, SOCK_STREAM,0);

	// specify an address for the socket
	struct sockaddr_in server_address;
	server_address.sin_family = AF_INET;
	server_address.sin_port = htons(PORTNUM);
	server_address.sin_addr.s_addr = INADDR_ANY;

	//bind the socket to our specified IP and port
	bind(server_socket, (struct sockaddr*) &server_address, sizeof(server_address));

	//listen for connection requests
	listen(server_socket, 5);

	//gotta send it to the client
	int client_socket;
	client_socket = accept(server_socket, NULL, NULL); //change null's if you want to connect outside of the machine

	//send the message
	send(client_socket, server_message, sizeof(server_message), 0);

	//and then close the socket
	close(server_socket);
	return 0;
}

