#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>

#define BUFFER_SIZE 4096


int parse(const char* request){
	
	const char *start_of_path = strchr(request, ' ') + 1;
	const char *end_of_path = strchr(start_of_path, ' ');
	size_t len = end_of_path - start_of_path;
	char dest[32] = {0};
	memcpy(dest, start_of_path, end_of_path - start_of_path);
	dest[end_of_path - start_of_path] = '\0';
	if (strcmp(dest, "/") == 0) {
		printf("Path is root: %s\n", dest);
		printf("Extracted path: %.*s\n", (int)(end_of_path - start_of_path), dest);
		return 1;
	}
	else {
		printf("Path is not root: %s\n", dest);
		printf("Extracted path: %.*s\n", (int)(end_of_path - start_of_path), dest);
		return 0;
	}
}
  

void *handle_client(void *arg) {
    // Copy the socket descriptor and free the heap memory
    int client_fd = *(int *)arg;
    free(arg);

    char buffer[1024] = {0};
    ssize_t bytes_read = recv(client_fd, buffer, sizeof(buffer) - 1, 0);

	// sleep 2s
	sleep(2);
    
    if (bytes_read > 0) {
        // Parse request here if needed (buffer contains the HTTP request)
		//printf("Received request:\n%s\n", buffer);
		parse (buffer);
		if (parse(buffer) == 1) {
        const char *response = 
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/plain\r\n"
            "Content-Length: 14\r\n"
            "\r\n"
            "Hello, World!\n";
		
        send(client_fd, response, strlen(response), 0);
		}
		else {
			
			const char *response = 
			"HTTP/1.1 404 Not Found\r\n"
			"Content-Type: text/plain\r\n"
			"Content-Length: 1\r\n"
			"\r\n"
			"Not Found\n";
		
		send(client_fd, response, strlen(response), 0);
		}
    }



    close(client_fd);
    return NULL;
}


int main() {
	// Disable output buffering
	setbuf(stdout, NULL);
 	setbuf(stderr, NULL);

	char buffer[BUFFER_SIZE] = {0};


	// You can use print statements as follows for debugging, they'll be visible when running tests.
	printf("Logs from your program will appear here!\n");

	// TODO: Uncomment the code below to pass the first stage
	
	int server_fd, client_addr_len;
	struct sockaddr_in client_addr;
	
	int err = 0;



	server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_fd == -1) {
		printf("Socket creation failed: %s...\n", strerror(errno));
		return 1;
	}
	
	// Since the tester restarts your program quite often, setting SO_REUSEADDR
	// ensures that we don't run into 'Address already in use' errors
	int reuse = 1;
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
		printf("SO_REUSEADDR failed: %s \n", strerror(errno));
		return 1;
	}
	
	struct sockaddr_in serv_addr = { .sin_family = AF_INET ,
									 .sin_port = htons(4221),
									 .sin_addr = { htonl(INADDR_ANY) },
									};
	
	if (bind(server_fd, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) != 0) {
		printf("Bind failed: %s \n", strerror(errno));
		return 1;
	}
	
	int connection_backlog = 5;
	if (listen(server_fd, connection_backlog) != 0) {
		printf("Listen failed: %s \n", strerror(errno));
		return 1;
	}
	
	printf("Waiting for a client to connect...\n");
	
	
	while (err==0){

	// Accept a client connection and put it in a new socket descriptor
	client_addr_len = sizeof(client_addr);
	int client_fd = accept(server_fd, (struct sockaddr *) &client_addr, &client_addr_len);
	if (client_fd < 0) {
    perror("accept");
    continue;
}
	printf("Client connected\n");


	// Allocate client_fd on the heap so threads don't overwrite each other's FD
    int *client_ptr = malloc(sizeof(int));
    if (!client_ptr) {
        close(client_fd);
        continue;
    }
       
	*client_ptr = client_fd;

	pthread_t thread_id;
    	if (pthread_create(&thread_id, NULL, handle_client, client_ptr) != 0) {
           	perror("pthread_create");
            free(client_ptr);
           	close(client_fd);
        continue;
    	}

		pthread_detach(thread_id);  // thread cleans itself up when done; no join needed
        // Do NOT recv or close client_fd here; the thread owns it now.


	
	}
	close(server_fd);

	return 0;
}



// testing change