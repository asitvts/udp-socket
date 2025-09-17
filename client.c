#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include <sys/select.h>


// macros

#define PORT 2000
#define BUF 256


//global variables

int client_fd;
struct sockaddr_in server_addr;

void sig(int s){
	if(s==SIGINT){
		printf("\nclosing client\n");
		close(client_fd);
		exit(0);
	}
}


int main(){

	signal(SIGINT,sig);
	
	
	client_fd = socket(AF_INET, SOCK_DGRAM, 0);
	if(client_fd==-1){
		perror("error");
		return 1;
	}
	
	
	
	memset(&server_addr, 0, sizeof(server_addr));
	server_addr.sin_family=AF_INET;
	inet_pton(AF_INET, "127.0.0.1",&server_addr.sin_addr);
	server_addr.sin_port = htons(PORT);
	
	printf("ready to send data\n");
	
	char buf[BUF]={0};
	
	fd_set readfds;
	int max = STDIN_FILENO > client_fd ? STDIN_FILENO : client_fd;
	
	while(1){
	
		FD_ZERO(&readfds);
		FD_SET(client_fd,&readfds);
		FD_SET(STDIN_FILENO,&readfds);
		
		int select_ret = select(max+1, &readfds, NULL, NULL, NULL);
		if(select_ret == -1){
			perror("err");
			continue;
		}
		
		if(FD_ISSET(STDIN_FILENO, &readfds)){
		
			char* string = NULL;
			size_t size=0;
			ssize_t bytes_read = getline(&string, &size, stdin);
			
			if(bytes_read<0){
				printf("error while reading from stdin\n");
				free(string);
				string=NULL;
				continue;
			}
			
			string[strcspn(string,"\n")]='\0';
			
			int bytes_sent=sendto(client_fd, string, strlen(string), 0, (struct sockaddr*)&server_addr, sizeof(server_addr));
			if(bytes_sent<0){
				perror("err");
				free(string);
				string=NULL;
				continue;
			}
			
			if(strcmp(string,"close")==0){
				printf("closing\n");
				free(string);
				string=NULL;
				break;
			}
		}
		
		
		
		
		if(FD_ISSET(client_fd, &readfds)){
			
			memset(buf, 0, BUF);
			
			
			socklen_t server_len = sizeof(server_addr);
			int bytes_read = recvfrom(client_fd, buf, BUF-1, 0, (struct sockaddr*)&server_addr, &server_len);
			
			
			if(bytes_read<=0){
				printf("err:\n");
				continue;
			}
			
			
			buf[bytes_read]='\0';
		
			printf("[ip: 127.0.0.1 , port : %d] : %s\n", PORT ,buf);
			
			if(strcmp(buf, "close")==0){
				printf("this client closed\n");
				continue;
			}
		
		}
		
	}
	
	close(client_fd);
	printf("client closed\n");
	
	
	return 0;
}





