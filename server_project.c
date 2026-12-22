#include "http-server.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>

typedef struct{
	char user[16];
	char message[16];
} reaction;

typedef struct{
	int id;
	char timestamp[20];
	char user[16];
	char message[256];
	int num_reactions;
	reaction reactions[100];
} post;

static post posts[100000];
static int num_posts = 0;



int main(int argc, char *argv[])
{
	int port = 0;
	if(argc >= 2)
	{

		port = atoi(argv[1]);
	}
	start_server(&handle_request, port);
}
