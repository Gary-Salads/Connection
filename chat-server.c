#include "http-server.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>

typedef struct {

	char user[16];
	char message[16];
} reaction;

typedef struct {

	int id;
	char timestamp[20];
	char user[16];
	char message[256];
	int num_reactions;
	reaction reactions[100];
} post;

static post posts[100000];
static int num_posts = 0;

// Returns 200 on success, otherwise the HTTP error code.
int add_post(char *username, char *message) {

	if (strlen(username) > 15 || strlen(message) > 255) return 400;
	if (num_posts >= 100000) return 500;

	post *p = &posts[num_posts];
	p->id = num_posts + 1;
	time_t now = time(NULL);
	strftime(p->timestamp, 20, "%Y-%m-%d %H:%M:%S", localtime(&now));
	strcpy(p->user, username);
	strcpy(p->message, message);
	num_posts++;
	return 200;
}

int add_reaction(char *username, char *message, char *id) {

	int n = atoi(id);
	if (n < 1 || n > num_posts) return 400;
	if (strlen(username) > 15 || strlen(message) > 15) return 400;

	post *p = &posts[n - 1];
	if (p->num_reactions >= 100) return 500;

	reaction *r = &p->reactions[p->num_reactions];
	strcpy(r->user, username);
	strcpy(r->message, message);
	p->num_reactions++;
	return 200;
}

// Turns %XX into a byte and + into a space, in place.
void decode(char *s) {

	char *w = s;
	for (char *r = s; *r; r++) {

		if (*r == '%' && r[1] && r[2]) {

			char hex[3] = {
				r[1], r[2], 0 };
			*w++ = (char)strtol(hex, NULL, 16);
			r += 2;
		} else if (*r == '+') {

			*w++ = ' ';
		} else {

			*w++ = *r;
		}
	}
	*w = 0;
}

// Copies the value of "name=" from the query into out. Returns 0 if missing or empty.
int get_param(char *query, char *name, char *out, int size) {

	if (query == NULL) return 0;
	int n = strlen(name);
	char *p = query;
	while (p != NULL && *p) {

		if (strncmp(p, name, n) == 0 && p[n] == '=') {

			p += n + 1;
			int len = strcspn(p, "&");
			if (len >= size) len = size - 1;
			memcpy(out, p, len);
			out[len] = 0;
			decode(out);
			return out[0] != 0;
		}
		p = strchr(p, '&');
		if (p) p++;
	}
	return 0;
}

// Writes the whole response to the client.
void send_response(int client, int code) {

	char line[1024];
	int n;

	if (code != 200) {

		char *reason = "Internal Server Error";
		if (code == 400) reason = "Bad Request";
		if (code == 404) reason = "Not Found";
		n = snprintf(line, sizeof(line),
				"HTTP/1.1 %d %s\r\nContent-Type: text/plain\r\n\r\n%s\n",
				code, reason, reason);
		write(client, line, n);
		return;
	}

	char *header = "HTTP/1.1 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\n\r\n";
	write(client, header, strlen(header));
	for (int i = 0; i < num_posts; i++) {

		post *p = &posts[i];
		n = snprintf(line, sizeof(line), "[#%d %s] %15s: %s\n",
				p->id, p->timestamp, p->user, p->message);
		write(client, line, n);
		for (int j = 0; j < p->num_reactions; j++) {

			reaction *r = &p->reactions[j];
			n = snprintf(line, sizeof(line), "%25s(%s)  %s\n", "", r->user, r->message);
			write(client, line, n);
		}
	}
}

// Every response is sent from a child process.
void reply(int client, int code) {

	pid_t pid = fork();
	if (pid == 0) {

		send_response(client, code);
		_exit(0);               // child never returns
	} else if (pid < 0) {

		perror("fork");
		send_response(client, code);   // fall back to the parent
	}
	// parent: return right away, don't wait
}

void handle_request(char *request, int client) {

	// reap any children that have already finished
	while (waitpid(-1, NULL, WNOHANG) > 0);

	char path[2048];
	if (sscanf(request, "%*s %2047s", path) != 1) {

		reply(client, 400);
		return;
	}
	char *query = strchr(path, '?');
	if (query) {

		*query = 0;
		query++;
	}

	char user[300], message[300], id[300];

	if (strcmp(path, "/chats") == 0) {

		reply(client, 200);
	} else if (strcmp(path, "/post") == 0) {

		int code = 400;
		if (get_param(query, "user", user, 300) &&
				get_param(query, "message", message, 300))
			code = add_post(user, message);
		reply(client, code);
	} else if (strcmp(path, "/react") == 0) {

		int code = 400;
		if (get_param(query, "user", user, 300) &&
				get_param(query, "message", message, 300) &&
				get_param(query, "id", id, 300))
			code = add_reaction(user, message, id);
		reply(client, code);
	} else {

		reply(client, 404);
	}
}

int main(int argc, char *argv[]) {

	int port = 0; // 0 lets the operating system pick an open port
	if (argc >= 2) {

		port = atoi(argv[1]);
	}
	start_server(&handle_request, port);
}

