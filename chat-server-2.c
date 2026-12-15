/* TODO  
	USER:
	> TOP PRIORITY
	- Have the ability to create a new chat
	- Have the ability to send messages in the current chat a user is in
	- Have the ability to display the current chat
	- Have the ability to react to a message in the current chat
	
	> SECONDARY
	- Have the ability to join another user-made group chat
	- Have the ability to create a new account
	- Have the ability to change the password of a private chat


	SERVER:
	- Concurrently manage multiple users
	- Create a log-in prompt for users
		- Hash and store passwords
	- Create new user accounts
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include "http-server.h"

#define INIT_HISTORY_LENGTH 16

#define RESIZE_FACTOR 2

#define MAX_HISTORY_LENGTH 100000
#define MAX_MESSAGE_LENGTH 256 // 255 bits + Null Terminator
#define MAX_USERNAME_LENGTH 16 // 15 bits + Null Terminator

#define MAX_USER_COUNT 64
#define MAX_CHAT_COUNT 8


/* [HELPER FUNCTION]
 * Clears the terminal of the given client
 *
 * PARAMETERS:
 *	client	:	Given client
 */
void clear_screen(int client)
{
    send(client, "\033[2J\033[H\033[3J\r", strlen("\033[2J\033[H\033[3J\r"), 0);
}

/* [HELPER FUNCTION]
 * [WARNING: MALLOC]
 * Combines a given NULL-terminated array of strings into one string.
 *
 * PARAMETERS:
 *	strs	:	Given array of strings
 *
 * RETURNS:
 *	A combined string.
 */
char* strcmb(char** strs)
{
	// Calculate the total length of the given strings
	int len = 0;
	for (int i = 0; strs[i] != NULL; ++i)
	{
		len += strlen(strs[i]);
	}

	char* string = malloc(sizeof(char) * len + 1);
	// If the given strings is empty, return an empty string.
	if (strs[0] == NULL)
	{
		string[0] = '\0';
		return string;
	}
	// Otherwise, concatenate the given strings into one string.
	char* ptr = string;
	for (int i = 0; strs[i] != NULL; ++i)
	{
		strcpy(ptr, strs[i]);
		ptr += strlen(strs[i]);
	}
	return string;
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

// TODO: Find a way to get the IP Address of a User when they are logged in. (Security Reasons)
typedef struct User // Will be malloc'd
{
	uint32_t user_id; // -1: Anonymous; 0,...,MAX_USER_COUNT-1: Registered Users
	char* username; // I would like to format the username so that it is right-aligned.
	char* password; // Hashed Password
	int current_chat; // This should change whenever the user wants to go to another chat; 0: General; 1,...,7: Custom Chat
} User;

typedef struct Message // Will be malloc'd
{
	uint32_t message_id;
	char time[20]; // Format: "YYYY-MM-DD HH:MM:SS\0"
	User* user; // TODO: Handle the case when the user is deleted...
	char* message; // Will be malloc'd
} Message;

typedef struct Chat // Will be malloc'd
{
	int chat_id; // 0: General; 1,...,7: User-Generated
	User* owner; // TODO: Handle the case when the owner is deleted...
	uint8_t privacy_level; // 0: Public; 1: Private
	char* password; // (malloc'd array) Should only be requested if the chat is private; MAYBE NOT MALLOC (WE CAN HASH THIS)
	
	Message** history; // Pointer to a dynamic (malloc'd) array of pointers; The dynamic array stores previous messages (which are malloc'd)
	int message_count;
} Chat;

/// Database ///////////////
User* users[MAX_USER_COUNT];
Chat* chats[MAX_CHAT_COUNT];

uint16_t user_count = 0;
uint16_t chat_count = 0;
////////////////////////////
/* [HELPER FUNCTION]
 * Checks if a given chat is in the database.
 *
 * PARAMETERS:
 *	chat	:	Given chat
 *
 * RETURNS:
 *	1	:	If the given chat is in the database
 *	0	:	Otherwise
 */
int verify_chat(Chat* chat)
{
	if (chat == NULL)
	{
		return 0;
	}
	for (int i = 0; i < MAX_CHAT_COUNT; ++i)
	{
		if (chats[i] != NULL && chats[i]->chat_id == chat->chat_id)
		{
			return 1;
		}
	}
	return 0;
}

/* [HELPER FUNCTION]
 * Returns the user_id associated with a given username is in the database.
 * 
 * PARAMETERS:
 * 	username	:	Given username
 * 
 * RETURNS: 
 *	user_id	:	If the given username is in the database
 *	-1		:	Otherwise
 */
int find_user(char* username)
{
	if (username == NULL)
	{
		return -1;
	}
	for (int i = 0; i < MAX_USER_COUNT; ++i)
	{
		if (users[i] != NULL && strcmp(users[i]->username, username) == 0)
		{
			return i;
		}
	}
	return -1;
}

/* [HELPER FUNCTION]
 * Recursively free's all memory allocations associated with the history of a chat referenced by the given pointer.
 *
 * PARAMETERS:
 *	chat	:	Given pointer
 */
void free_history(Chat* chat)
{
	if (!verify_chat(chat))
	{
		return;
	}
	Message* current_message = NULL;
	for (int i = 0; i < chat->message_count; ++i)
	{
		current_message = (chat->history)[i];
		free(current_message->message);
		current_message->message = NULL;
		free(current_message);
		chat->history[i] = NULL;
	}
	free(chat->history);
	chat->history = NULL;
}

/* [MAIN FUNCTION]
 * Creates a new chat with the given privacy level and setting the given registered user as the owner.
 *
 * PARAMETERS:
 *	username			:	Given registered user's username
 *	password			:	Given registered user's password
 *	privacy_level		:	Given privacy level:
 *							0 	-	Public
 *							1	-	Private
 * 
 * RETURNS:
 *	New chat_id	:	If a new chat was created successfully
 *	-1			:	If the server is full
 *	-2			:	If the user is not registered in the database
 *	-3			:	If the user exists but the given password does not match the user's password
 *	-4			:	If privacy_level is invalid
 *	-5			:	If the privacy_level is private AND password and confirmation do not match
 *	-9			:	Internal Server Error
 */
int create_chat(char* username, char* password, uint8_t privacy_level, char* chat_password, char* chat_confirm_password)
{
	// Check if the server is full
	if (chat_count >= MAX_CHAT_COUNT)
	{
		return -1;
	}

	// Check if the user is registered
	int user_id = find_user(username);
	if (user_id == -1)
	{
		return -2;
	}

	// Check if the given user password doesn't match
	User* user = users[user_id];
	if (strcmp(user->password, password) != 0)
	{
		return -3;
	}

	// Check if the privacy_level is invalid
	if (privacy_level != 0 && privacy_level != 1)
	{
		return -4;
	}

	// Assuming that the chat is private, check if the password matches the confirmation
	if (privacy_level == 1 && strcmp(chat_password, chat_confirm_password) != 0)
	{
		return -5;
	}

	Chat* chat = malloc(sizeof(Chat));
	// Check if the allocation was successful
	if (chat == NULL)
	{
		return -9;
	}
	chat->history = malloc(sizeof(char*) * INIT_HISTORY_LENGTH);
	// Check if the allocation was successful
	if (chat->history == NULL)
	{
		return -9;
	}

	
	// Linearly searches for a free chat_id slot
	for (int i = 0; i < MAX_CHAT_COUNT; ++i)
	{
		if (chats[i] == NULL)
		{
			chats[i] = chat;
			++chat_count;
			
			chat->chat_id = i;
			chat->owner = user;
			chat->privacy_level = privacy_level;
			chat->password = (privacy_level)? malloc(sizeof(char)*strlen(chat_password)+1): NULL;
			if (chat->password != NULL)
			{
				strcpy(chat->password, chat_password);
			}
			chat->message_count = 0;
			break;
		}
	}
	return chat->chat_id;
}

/* [HELPER FUNCTION]
 * Resizes the capacity of the given chat's history by the RESIZE_FACTOR.
 *
 * PARAMETERS:
 *	chat	:	Given chat
 *
 * RETURNS:
 *	1	:	Resize was successful
 *	0	:	Otherwise
 */
int resize_history(Chat* chat)
{
	// Verify if the given chat is valid
	if (!verify_chat(chat))
	{
		return 0;
	}

	Message** new_history = malloc(sizeof(chat->history) * RESIZE_FACTOR);
	// Check if a new allocation can be made
	if (new_history == NULL)
	{
		return 0;
	}

	// Copy old messages into the new history
	for (int i = 0; i < chat->message_count; ++i)
	{
		new_history[i] = (chat->history)[i];
	}
	free_history(chat);
	chat->history = new_history;
	return 1;
}

// TODO: The chat can only be deleted if:
//		(I) The chat is not the general chat (chat_id != 1)
//		(II) The user requesting the deletion is the owner.
//			 (i) Make sure to take care of the edge case where the owner is deleted...
// TODO: Refactor to consider password malloc; WAIT since the password is hashed, it should just be a 256 byte array...
/* [MAIN FUNCTION]
 * Deletes the given chat from the database.
 * 
 * PARAMETERS:
 *	chat	:	Given chat
 */
void delete_chat(Chat* chat)
{
	if (!verify_chat(chat))
	{
		return;
	}
	free_history(chat);
	// Remove the chat from the database
	for (int i = 0; i < MAX_CHAT_COUNT; ++i)
	{
		if (chats[i]->chat_id == chat->chat_id)
		{
			chats[i] = NULL;
			break;
		}
	}
	free(chat);
	--chat_count;
}

/* [HELPER FUNCTION]
 * Checks if the given username has the appropriate length.
 * 
 * PARAMETERS:
 *	username	:	Given username
 *
 * RETURNS:
 *	1	:	If the given username is valid
 *	0	:	Otherwise
 */
int verify_username_length(char* username)
{
	if (username == NULL)
	{
		return 0;
	}
	if (strlen(username) >= MAX_USERNAME_LENGTH)
	{
		return 0;
	}
	return 1;
}

/* [HELPER FUNCTION]
 * Checks if the given username is available.
 * 
 * PARAMETERS:
 *	username	:	Given username
 *
 * RETURNS:
 *	1	:	If the given username is available
 *	0	:	Otherwise
 */
int verify_username_availability(char* username)
{
	if (username == NULL)
	{
		return 0;
	}
	for (int i = 0; i < MAX_USER_COUNT; ++i)
	{
		if (users[i] != NULL && strcmp(users[i]->username, username) == 0)
		{
			return 0;
		}
	}
	return 1;
}

/* [MAIN FUNCTION]
 * Creates a new user with the given information.
 *
 * PARAMETERS:
 *	username	:	Given username
 *	password	:	Given password
 *	confirm		:	Given password confirmation
 * 
 * RETURNS:
 *	New user_id	:	If a new user was created successfully
 *	-1			:	If the server is full
 *	-2			:	If the given username is too long
 *	-3			:	If the given username is already taken
 *	-4			:	If the password and the confirmation do not match
 *	-9			:	Internal Server Error
 */
int create_user(char* username, char* password, char* confirm)
{
	// Check if the server is full
	if (user_count >= MAX_USER_COUNT)
	{
		return -1;
	}

	// Check if the username is valid
	if (!verify_username_length(username))
	{
		return -2;
	}

	// Check if the username is already taken
	if (!verify_username_availability(username))
	{
		return -3;
	}

	// Check if the password matches the confirmation
	if (strcmp(password, confirm) != 0)
	{
		return -4;
	}

	User* user = malloc(sizeof(User));
	// Check if the allocation was successful
	if (user == NULL)
	{
		return -9;
	}

	// Linearly searches for and assigns the first available slot in users array
	for (int i = 0; i < MAX_USER_COUNT; ++i)
	{
		if (users[i] == NULL)
		{
			users[i] = user;
			++user_count;
			
			user->user_id = i;
			strcpy(user->username, username);
			strcpy(user->password, password);
			user->current_chat = 0;
			return i;
		}
	}
	return -9;
}

// TODO: Create the ability to delete users; TODO: When the user is an owner of a chat, delete the chat

// TODO: Create the ability to transfer ownership of a chat

// TODO: When reading messages, check if the user exists; If the user doesn't exists, replace the name with an anonymous User struct with the username "DELETED USER"



/* [HELPER FUNCTION]
 * Checks if the given message has the appropriate length.
 * 
 * PARAMETERS:
 *	message	:	Given message
 *
 * RETURNS:
 *	1	:	If the given message is valid
 *	0	:	Otherwise
 */
int verify_message_length(char* message)
{
	if (message == NULL)
	{
		return 0;
	}
	if (strlen(message) >= MAX_MESSAGE_LENGTH)
	{
		return 0;
	}
	return 1;
}

/* [HELPER FUNCTION]
 * Checks if the given password matches the given user's password.
 *
 * PARAMETERS:
 *	user		:	Given user
 *	password	:	Given password to check
 *
 * RETURNS:
 *	1	:	If the password matches the user's password
 *	0	:	Otherwise
 */
int verify_password(User* user, char* password)
{
	if (user == NULL)
	{
		return 0;
	}
	if (password == NULL)
	{
		return 0;
	}
	if (strcmp(user->password, password) != 0)
	{
		return 0;
	}
	return 1;
}

/* [MAIN FUNCTION]
 * Posts the given message into the chat that the given user is currently in.
 * 
 * PARAMETERS:
 *	username	:	Given user's username
 *	password	:	Given user's password
 *	message		:	Given message
 *
 * RETURNS:
 *	1	:	If the message was posted successfully
 *	0	:	If the username is invalid OR the message is invalid
 *	-1	:	If the server is full
 *	-2	:	If the password doesn't match (Private Chat Only)
 */
int post(char* username, char* password, char* message)
{
	// Check if the username length and message length are appropriate
	if (!verify_username_length(username) && !verify_message_length(message))
	{
		return 0;
	}
	int user_id = find_user(username);
	User* user = NULL;
	// Anonymous Users
	if (user_id == -1)
	{
		user = malloc(sizeof(User));
		// Check if the allocation was successful
		if (user == NULL)
		{
			return -1;
		}
		user->user_id = -1;
		user->username = malloc(sizeof(char)*MAX_USERNAME_LENGTH);
	printf("The problem is this strcpy...\n");
		strcpy(user->username, username);
		user->current_chat = 0;
	}
	// Registered Users
	else
	{
		user = users[user_id];
	}


	Message* m = malloc(sizeof(Message));
	// Check if the allocation was successful
	if (m == NULL)
	{
		return -1;
	}
	m->message = malloc(strlen(message) + 1);
	// Check if the allocation was successful
	if (m->message == NULL)
	{
		return -1;
	}
	strcpy(m->message, message);
	m->user = user;


	Chat* chat = chats[user->current_chat];
	// Check if chat has reached maximum capacity
	if (chat->message_count >= MAX_HISTORY_LENGTH)
	{
		return -1;
	}
	// Check if user password match for Private Chat
	if (chat->privacy_level == 1 && !verify_password(user, password))
	{
		return -2;
	}
	// Same process for all 3 types of chats
	m->message_id = chat->message_count;
	chat->history[chat->message_count] = m;
	++chat->message_count;
	return 1;
}

// TODO: Create a react function.



//////   UI FUNCTIONS   /////////////////////////
/* [HELPER FUNCTION]
 * Given a given untouched request, copies the address of the host onto the given character array.
 * 
 * PARAMETERS:
 *	request	:	Given untouched request
 *	dest	:	Given character array (22 bytes recommended)
 */
void get_host(char* request, char* dest)
{
	char* ptr = strstr(request, "Host: ");
	ptr += strlen("Host: ");
	char* ptr2 = strstr(ptr, "\r");
	char temp = '\0';
	temp = *ptr2;
	*ptr2 = '\0';
	sprintf(dest, "%s", ptr);
	*ptr2 = temp;
	temp = '\0';
}

/* [HELPER FUNCTION]
 * [WARNING: MALLOC]
 * Writes the 404 : Not Found page.
 *
 * PARAMETERS:
 *	host	:	Given host address
 *
 * RETURNS:
 *	An allocated character array representing the 404 : Not Found page.
 */
char* not_found(char* host)
{
	char* tokens[5] = 
	{"404 : Not Found\r\n",
	 "Back to home page: http://", host, "/home\r\n\r\n",
	 NULL};
	return strcmb(tokens);
}

/* [HELPER FUNCTION]
 * [WARNING: MALLOC]
 * Writes the home page.
 *
 * PARAMETERS:
 *	host	:	Given host address
 *
 * RETURNS:
 *	An allocated character array representing the home page.
 */
char* home(char* host)
{
	char* tokens[11] = 
	{"Host: ", host, "\r\n\r\n",
	 "Welcome!\r\n",
	 "For the best experience, please use a Terminal or a Shell.\r\n\r\n",
	 "Need help getting started?\r\n",
	 "Try: http://", host, "/guide\r\n\r\n",
	 "NOTE: You can anonymously join the General server chat, but must create an account to access a user-made chat.\r\n\r\n",
	 NULL};
	return strcmb(tokens);
}

/* [HELPER FUNCTION]
 * [WARNING: MALLOC]
 * Writes the guide page.
 *
 * PARAMETERS:
 *	host	:	Given host address
 *
 * RETURNS:
 *	An allocated character array representing the guide page.
 */
char* guide(char* host)
{
	char* tokens[25] =
	{"Host: ", host, "\r\n\r\n",
	 "SERVER GUIDE\r\n",
	 "NAVIGATION AND USE:\r\n",
	 "All navigation and execution of commands take form of the url:\r\n\r\n",
	 "http://<host><command>\r\n\r\n\r\n",
	 "EXAMPLE:\r\nLet's say the host is 100.67.23.52:8000\r\n",
	 "To go to the home page, go to the url:\r\n\r\n",
	 "http://100.67.23.52:8000/home\r\n\r\n\r\n",
	 "LIST OF COMMANDS:\r\n",
	 "COMMON COMMANDS:\r\n",
	 "/home\r\n",
	 "/guide\r\n",
	 "/commands\r\n\r\n",
	 "ACCOUNT COMMANDS:\r\n",
	 "/create-account?user=<username>&password=<password>&confirm=<password>\r\n",
	 "/delete-account?user=<username>&password=<password>&confirm=<password>\r\n\r\n",
	 "CHAT COMMANDS:\r\n",
	 "/post?user=<username>&message=<message>\r\n"
	 "/react?user=<username>&message=<message>&id=<message id>\r\n"
	 "/general\r\n",
	 "/join?<chat id>&pw=<chat password>&user=<username>&password=<password>\r\n\r\n\r\n",
	 "For a detailed breakdown of these commands, please use the command:\r\n",
	 "/commands\r\n\r\n",
	 NULL};
	return strcmb(tokens);
}

/* [HELPER FUNCTION]
 * [WARNING: MALLOC]
 * Writes the commands page.
 *
 * PARAMETERS:
 *	host	:	Given host address
 *
 * RETURNS:
 *	An allocated character array representing the commands page.
 */
char* commands(char* host)
{
	char* tokens[27] =
	{"Host: ", host, "\r\n\r\n",
	 "COMMANDS\r\n",
	 "/home\r\n",
	 "Redirects to the server's homepage.\r\n\r\n\r\n",
	 "/guide\r\n",
	 "Redirects to the server guide.\r\n\r\n\r\n",
	 "/commands\r\n",
	 "Redirects to a page that lists all of the server's commands.\r\n\r\n",
	 "/create-account?user=<username>&password=<password>&confirm=<password>\r\n",
	 "Creates a new server account with the given details.\r\n\r\n\r\n",
	 "/delete-account?user=<username>&password=<password>&confirm=<password>\r\n",
	 "Deletes an existing server account.\r\n\r\n\r\n",
	 "/post?user=<username>&password=<password>&message=<message>\r\n",
	 "Creates a new message in the current chat a user is in.\r\n",
	 "NOTE: The &password=<password> tag (your account password) is only necessary if you are posting in a private chat.\r\n\r\n\r\n",
	 "/react?user=<username>&password=<password>&message=<reaction>&id=<message id>\r\n",
	 "Creates a reaction to a message in the current chat a user is in.\r\n",
	 "NOTE: The &password=<password> tag (your account password) is only necessary if you are reacting to a post in a private chat.\r\n\r\n\r\n",
	 "/general\r\n",
	 "Join the server's general chat.\r\n\r\n\r\n",
	 "/join?<chat id>&pw=<chat password>&user=<username>&password=<password>\r\n",
	 "Join a specific chat in the server using the chat's ID.\r\n",
	 "NOTE: The user=<username>&password=<chat password> tag (user credentials) is only necessary if you are joining a user-made chat.\r\n",
	 "NOTE: The pw=<chat password> tag (the chat's password) is only necessary if you are joining a private chat.\r\n\r\n\r\n",
	 NULL};
	return strcmb(tokens);
}

// start_server calls this once for every request. request is the text of the
// HTTP request, and client is the socket to write the response to.
void handle_request(char *request, int client)
{
	// Getting Host Address
	char host[22];
	get_host(request, host);
	char current_time[20];
	store_current_time(current_time);
	printf("%s Request Detected\n", current_time);
	printf("Request: %s\n", request);


	// Parsing Request
	char* ptr = strstr(request, "GET ");
    char* message = not_found(host);
	int status = 404;

	// char test[257]; // TEST GROUP 1
	// int valid_test = 0; // TEST GROUP 1
	if (ptr != NULL)
    {
        ptr += 4;
		char* ptr2 = strstr(ptr, "?");
		char temp = '\0';
        if (ptr2 == NULL)
        {
            ptr2 = strstr(ptr, " ");
        }
        if (ptr2 != NULL)
        {
			temp = *ptr2;
            *ptr2 = '\0';
        }
		
		// Managing Request
        switch (strlen(ptr))
		{
			case 1: // TODO: Comment this out for PA5
			{
				// Shortcut for /home
				if (strcmp(ptr, "/") == 0)
				{
					status = 200;
					message = home(host);
				}
			}
			case 3:
			{
				if (strcmp(ptr, "/hi") == 0)
				{
					status = 200;
					char* tokens[4] =
					{"Hello, po!\r\n",
					 "I have made a very rudimentary webserver... it's still in the making tho...\r\n",
					 "unfortunately, I was not able to submit this on time...\r\n\r\n",
					 NULL};
					message = strcmb(tokens);
				}
			}
			case 5:
			{
				if (strcmp(ptr, "/haha") == 0)
				{
					status = 200;
					char* tokens[2] =
					{"What's so funny???\r\n\r\n",
					 NULL};
					message = strcmb(tokens);
					break;
				}
				if (strcmp(ptr, "/home") == 0)
				{
					status = 200;
					message = home(host);
					// sprintf(test, "ID: %d\r\n", client); // TEST GROUP 1
					// valid_test = 1; // TEST GROUP 1
					break;
				}
				if (strcmp(ptr, "/join") == 0)
				{
					// TODO: Check if the username and password are valid
					// Check if the given request is a valid chat_id
					// If the chat_id is not valid, send them to general (chat_id == 1)
					// TODO: Figure out what status code to put...
				}
				if (strcmp(ptr, "/post") == 0)
				{
					*ptr2 = temp;
					temp = '\0';
					ptr += 5;
					// TODO: Parse the message
					char* username = strstr(ptr, "username="); // TODO
					char* password = strstr(ptr, "password="); // TODO
					char* message = strstr(ptr, "message="); // TODO
					
					printf("Passed Parse\n");
					int result = post(username, password, message);
					switch(result)
					{
						case 1:
						{
							status = 200;
							break;
						}
						case 0:
						{
							status = 400;
							break;
						}
						case -1:
						{
							status = 500;
							break;
						}
						case -2:
						{
							status = 400;
							printf("Failed Authentication Detected\n");
							break;
						}
					}
					break;
				}
				if (strcmp(ptr, "/read") == 0)
				{
					// TODO: Print out the history of the chat the user is currently in (create a function to do this)
					// TODO: Figure out what status code to put...
					break;
				}
			}
			case 6:
			{
				if (strcmp(ptr, "/chats") == 0)
				{
					// TODO: Use the same function as in "/read"
					break;
				}
				if (strcmp(ptr, "/guide") == 0)
				{
					status = 200;
					message = guide(host);
					break;
				}
			}
			case 8:
			{
				if (strcmp(ptr, "/general") == 0)
				{
					// TODO: Create a read function.
					break;
				}
			}
			case 9:
			{
				if (strcmp(ptr, "/commands") == 0)
				{
					message = commands(host);
					break;
				}
			}
			case 15:
			{
				if (strcmp(ptr, "/create-account") == 0)
				{
					// TODO: Create a create_account function
					break;
				}
				if (strcmp(ptr, "/delete-account") == 0)
				{
					// TODO: Create a delete_account function
					break;
				}
			}
		}
    }
    send_status(client, status);
	clear_screen(client);
    send(client, message, strlen(message), 0);
	free(message);
	// TEST GROUP 1
	// if (valid_test)
	// {
	// 	send(client, test, strlen(test), 0);
	// }
}

/* [HELPER FUNCTION]
 * Initializes the data server's database.
 *
 * RETURNS:
 *	1	:	If the database initialized successfully
 *	0	:	Otherwise
 */
int init_data()
{
	for (int i = 0; i < MAX_USER_COUNT; ++i)
	{
		users[i] = NULL;
	}
	for (int i = 0; i < MAX_CHAT_COUNT; ++i)
	{
		chats[i] = NULL;
	}
	// Initialize the General Chat
	Chat* chat = malloc(sizeof(Chat));
	// Check if the allocation was successful
	if (chat == NULL)
	{
		return 0;
	}
	chats[0] = chat;
	chat->chat_id = 0;
	chat->owner = NULL; // The only chat with NULL owner is General
	chat->privacy_level = 0;
	chat->password = NULL;
	chat->message_count = 0;
	chat->history = malloc(sizeof(char*) * INIT_HISTORY_LENGTH);
	// Check if the allocation was successful
	if (chat->history == NULL)
	{
		return 0;
	}
	++chat_count;
	return 1;
}

int main(int argc, char *argv[])
{
	// Initialize the server's database
	if (!init_data())
	{
		fprintf(stderr, "Not enough memory\n");
		return 1;
	}
	printf("Initialization Successful\n");
	printf("%d\n", chats[0]->message_count);
	// NOTE: Available Port Numbers: 1024, ..., 38528
	// 		 The check is managed by start_server
	int port = 0; // 0 lets the operating system pick an open port
	if (argc >= 2) {
        port = atoi(argv[1]);
    }
	printf("Host Address: \n");
    start_server(&handle_request, port);

	return 0;
}
