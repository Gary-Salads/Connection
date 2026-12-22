#include <helper.h>


/* [HELPER FUNCTION]
 * Sends the given status to the given client
 *
 * PARAMETERS
 * 	client	:	Given client
 * 	status	:	Given status
 */
void send_status(int client, int status)
{
	char* header = "HTTP/1.1 ";
	char status_str[5];
	sprintf(status_str, "%d ", status);
	char* message = NULL;
    char* content_type = "Content-Type: text/plain";
	switch (status)
    {
        case 200:
        {
			message = "OK";
            break;
        }
        case 400:
        {
			message = "Bad Request";
            break;
        }
        case 404:
        {
			message = "Not Found";
            break;
        }
        case 500:
        {
			message = "Internal Server Error";
            break;
        }
    }
 
	if (message != NULL)
    {
		char* contents[7] = {header, status_str, message, "\r\n", content_type, "\r\n\r\n", NULL};
		char* data = strcmb(contents);
        send(client, data, strlen(data), 0);
		free(data);
    }
}


/* [HELPER FUNCTION]
 * Stores the current time into the given buffer.
 * Format: "YYYY-MM-DD HH:MM:SS\0"
 * 
 * PARAMETERS:
 *	buffer	:	Character array to store the current time
 */
void store_current_time(char *buffer)
{
	time_t current_time = time(NULL);
    strftime(buffer, 20, "%Y-%m-%d %H:%M:%S", localtime(&current_time));
}














