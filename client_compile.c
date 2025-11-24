#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>

void error(const char *msg)
{
    perror(msg);
    exit(0);
}

int main(int argc, char *argv[])
{
    int sockfd, portno, n;
    struct sockaddr_in serv_addr;
    struct hostent *server;
    char buffer[1024];

    if (argc < 4) { // Exige: programa, host, porta, arquivo
        fprintf(stderr, "Uso: %s <hostname> <porta> <arquivo_cpp>\n", argv[0]);
        exit(0);
    }

    portno = atoi(argv[2]);
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) error("ERROR opening socket");

    server = gethostbyname(argv[1]);
    if (server == NULL) {
        fprintf(stderr, "ERROR, no such host\n");
        exit(0);
    }

    bzero((char *)&serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    bcopy((char *)server->h_addr_list[0],
          (char *)&serv_addr.sin_addr.s_addr,
          server->h_length);
    serv_addr.sin_port = htons(portno);

    if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0)
        error("ERROR connecting");

    // 1. Abrir o arquivo local para leitura
    FILE *fp = fopen(argv[3], "r");
    if (fp == NULL) {
        error("Erro ao abrir arquivo local");
    }

    // 2. Ler arquivo e enviar para o servidor
    while ((n = fread(buffer, 1, sizeof(buffer), fp)) > 0) {
        if (write(sockfd, buffer, n) < 0) {
             error("ERROR writing to socket");
        }
    }
    fclose(fp);

    // CRUCIAL: Avisa o servidor que terminamos de enviar o arquivo,
    // mas ainda queremos receber a resposta (SHUT_WR fecha a escrita).
    shutdown(sockfd, SHUT_WR);

    // 3. Ler a resposta do servidor (resultado da compilação/execução)
    printf("--- Resultado do Servidor ---\n");
    while ((n = read(sockfd, buffer, sizeof(buffer) - 1)) > 0) {
        buffer[n] = '\0'; // Garante terminação de string para printf
        printf("%s", buffer);
    }
    printf("\n-----------------------------\n");

    close(sockfd);
    return 0;
}