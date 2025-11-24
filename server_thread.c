#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>

void *client_handler(void *socket_desc)
{
    int sock = *(int *)socket_desc;
    char buffer[256];
    int n;

    bzero(buffer, 256);
    read(sock, buffer, 255);
    printf("Client: %s\n", buffer);

    write(sock, "Ack\n", 4);
    close(sock);

    free(socket_desc);
    pthread_exit(NULL);
}


void error(const char *msg)
{
    perror(msg);
    exit(1);
}
int main(int argc, char *argv[])
{
    int sockfd, newsockfd, portno;
    socklen_t clilen;
    char buffer[256];
    struct sockaddr_in serv_addr, cli_addr;
    int n;
    if (argc < 2)
    {
        fprintf(stderr, "ERROR, no port provided\n");
        exit(1);
    }
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
        error("ERROR opening socket");
    bzero((char *)&serv_addr, sizeof(serv_addr));
    portno = atoi(argv[1]);
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(portno);
    if (bind(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0)
        error("ERROR on binding");
    listen(sockfd, 5);
    while (1) {
        newsockfd = accept(sockfd, (struct sockaddr *)&cli_addr, &clilen);

        pthread_t thread;
        int *new_sock = malloc(sizeof(int));
        *new_sock = newsockfd;

        pthread_create(&thread, NULL, client_handler, new_sock);
        pthread_detach(thread);
    }
    close(sockfd);
    return 0;
}