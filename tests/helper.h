#ifndef HELPER_H
#define HELPER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>

#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>
#include <ctype.h>
#include <assert.h>
#include <signal.h>



/* [HELPER FUNCTION]
 * Sends the given status to the given client
 *
 * PARAMETERS
 * 	client	:	Given client
 * 	status	:	Given status
 */
void send_status(int client, int status);

/* [HELPER FUNCTION]
 * Stores the current time into the given buffer.
 * Format: "YYYY-MM-DD HH:MM:SS\0"
 * 
 * PARAMETERS:
 *	buffer	:	Character array to store the current time
 */
void store_current_time(char *buffer);














#endif
