#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>

// macros
#define PORT 2000
#define BUF 256

// global variables
int server_fd;
struct sockaddr_in server_addr;

void sig(int s) {
	if (s == SIGINT) {
		printf("\nclosing server\n");
		close(server_fd);
		exit(0);
	}
}

int main() {
	signal(SIGINT, sig);

	server_fd = socket(AF_INET, SOCK_DGRAM, 0);
	if (server_fd == -1) {
		perror("error");
		return 1;
	}

	memset(&server_addr, 0, sizeof(server_addr));
	server_addr.sin_family = AF_INET;
	server_addr.sin_addr.s_addr = INADDR_ANY;
	server_addr.sin_port = htons(PORT);

	int opt = 1;
	int sockopt_ret = setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
	if (sockopt_ret == -1) {
		perror("setsockopt");
	}

	int bind_ret = bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr));
	if (bind_ret == -1) {
		perror("bind");
		close(server_fd);
		return 2;
	}

	printf("server listening on port %d\n", PORT);

	char buf[BUF] = {0};

	fd_set readfds;
	int max = STDIN_FILENO > server_fd ? STDIN_FILENO : server_fd;

	struct sockaddr_in client_addr;
	socklen_t client_len = sizeof(client_addr);

	while (1) {
		FD_ZERO(&readfds);
		FD_SET(server_fd, &readfds);
		FD_SET(STDIN_FILENO, &readfds);

		int select_ret = select(max + 1, &readfds, NULL, NULL, NULL);
		if (select_ret == -1) {
			perror("select");
			continue;
		}

		// Handle incoming UDP packet
		if (FD_ISSET(server_fd, &readfds)) {
			memset(buf, 0, BUF);
			client_len = sizeof(client_addr);

			int bytes_read = recvfrom(server_fd, buf, BUF - 1, 0,
									  (struct sockaddr *)&client_addr, &client_len);

			if (bytes_read <= 0) {
				perror("recvfrom");
				continue;
			}

			buf[bytes_read] = '\0';

			char ip[INET_ADDRSTRLEN];
			inet_ntop(AF_INET, &client_addr.sin_addr, ip, sizeof(ip));
			int port = ntohs(client_addr.sin_port);
			printf("[ip: %s, port: %d] msg received: %s\n", ip, port, buf);

			if (strcmp(buf, "close") == 0) {
				printf("this client closed\n");
				continue;
			}
		}

		
		if (FD_ISSET(STDIN_FILENO, &readfds)) {
			char *line = NULL;
			size_t size = 0;
			ssize_t len = getline(&line, &size, stdin);

			if (len <= 0) {
				printf("error reading input\n");
				free(line);
				continue;
			}

			line[strcspn(line, "\n")] = '\0'; // remove newline

			int bytes_sent = sendto(server_fd, line, strlen(line), 0,
									(struct sockaddr *)&client_addr, client_len);
			if (bytes_sent < 0) {
				perror("sendto");
			} else {
				printf("sent to client: %s\n", line);
			}

			free(line);
		}
	}

	close(server_fd);
	printf("socket closed\n");

	return 0;
}

