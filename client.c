#include <stdio.h>
#include <stdlib.h>


#include <sys/types.h>
#include <sys/socket.h>


#include <netinet/in.h>

// NOTE: We should create a header file so that
// 		 MAX_SERVER_RESPONSE_LENGTH is only one value
//		 that is decided in the server.c file.
#define MAX_SERVER_RESPONSE_LENGTH 256 // TODO Placeholder
#define PORT_NUMBER 9000 // TODO Placeholder


int main()
{
	// Create Socket
	int client_socket; 

	if ((client_socket = socket(AF_INET, SOCK_STREAM, 0)) < 0)
	{
		perror("socket failed");
		exit(EXIT_FAILURE);
	}

	// Specify Socket Address
	struct sockaddr_in server_address;
	server_address.sin_family = AF_INET;
	server_address.sin_port = htons(PORT_NUMBER);
	server_address.sin_addr.s_addr = INADDR_ANY;
	
	//added initial connection
	int connection_status = connect(client_socket, (struct sockaddr *) &server_address, sizeof(server_address));
	if (connection_status == -1)
	{
		printf("ERROR: Connection failed\n");
	}

	// Receive Data
	char response[MAX_SERVER_RESPONSE_LENGTH];
	
	// Copying from the video
	recv(client_socket, &response, sizeof(response), 0);
	printf("Server: %s\n", response);
	
	close(client_socket);
	return 0;
}
