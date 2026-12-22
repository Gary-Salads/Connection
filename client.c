#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <sys/types.h>
#include <sys/socket.h>

#include <netinet/in.h>
#include <arpa/inet.h>

// Modifiable Parameters	TODO: Change IP to our server's address
#define IP "142.250.88.46"	// Google's IP Address
#define PORT_NUM 80			// Port for HTTP Connections


// NOTE: We should create a header file so that
// 		 MAX_SERVER_RESPONSE_LENGTH is only one value
//		 that is decided in the server.c file.
#define MAX_SERVER_RESPONSE_LENGTH 256 // TODO Placeholder


int main()
{
	// Create Socket File Descriptor
	int client_socket_FD = socket(AF_INET, SOCK_STREAM, 0);
	if (client_socket_FD < 0)
	{
		perror("socket failed");
		exit(EXIT_FAILURE);
	}

	printf("Break 1\n");
	// Specify Socket Address
	struct sockaddr_in server_address;
	server_address.sin_family = AF_INET;
	server_address.sin_port = htons(PORT_NUM); // htons := "Host to Network [Unsigned] Short"
	// server_address.sin_addr.s_addr = INADDR_ANY;
	inet_pton(AF_INET, IP, &server_address.sin_addr.s_addr); // inet_p := "IPv4 Presentation to Unsigned Integer"
	printf("Break 2\n");
	// printf("IP: %s\n", IP);
	// printf("PORT_NUM: %d\n", PORT_NUM);

	int connection_status = connect(client_socket_FD, (struct sockaddr *) &server_address, sizeof(server_address));
	// int connection_status = connect(client_socket_FD, &server_address, sizeof(server_address)); // Vid.2 Implementation; Buggy...
	printf("%d\n", connection_status);
	if (connection_status < 0)
	{
		printf("ERROR: Connection failed\n");
	}
	else
	{
		printf("Connected to %s:%d Successfully\n", IP, PORT_NUM);
	}

	printf("Break 3\n");

	// Receive Data
	char response[MAX_SERVER_RESPONSE_LENGTH];
	
	// Copying from the video
	recv(client_socket_FD, &response, sizeof(response), 0);
	printf("Server: %s\n", response);
	
	close(client_socket_FD);
	return 0;
}
