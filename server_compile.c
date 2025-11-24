#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>

void error(const char *msg)
{
    perror(msg);
    exit(1);
}

void *client_handler(void *socket_desc)
{
    int sock = *(int *)socket_desc;
    char buffer[1024];
    int n;
    
    // Gera nomes de arquivos únicos baseados no ID da thread
    // para evitar que dois clientes sobrescrevam o arquivo um do outro
    unsigned long id = (unsigned long)pthread_self();
    char src_filename[50];
    char exe_filename[50];
    sprintf(src_filename, "temp_%lu.cpp", id);
    sprintf(exe_filename, "temp_%lu.out", id);

    // 1. Receber o código fonte do cliente e salvar em arquivo
    FILE *fp = fopen(src_filename, "w");
    if (fp == NULL) {
        perror("Erro ao criar arquivo temporario");
        close(sock);
        free(socket_desc);
        return NULL;
    }

    // Loop de leitura: lê enquanto houver dados vindo do cliente
    while ((n = read(sock, buffer, sizeof(buffer))) > 0) {
        fwrite(buffer, 1, n, fp);
    }
    fclose(fp);

    // 2. Compilar e Executar
    // O comando tenta compilar. Se falhar, mostra erro.
    // Se sucesso (&&), executa o binário.
    // "2>&1" redireciona erros (stderr) para a saída padrão (stdout) para enviarmos ao cliente.
    char command[512];
    sprintf(command, "g++ %s -o %s 2>&1 && ./%s 2>&1", src_filename, exe_filename, exe_filename);

    FILE *cmd_pipe = popen(command, "r");
    if (cmd_pipe == NULL) {
        write(sock, "Erro ao invocar compilador\n", 27);
    } else {
        // 3. Ler a saída do comando e enviar de volta ao cliente
        while ((n = fread(buffer, 1, sizeof(buffer), cmd_pipe)) > 0) {
            write(sock, buffer, n);
        }
        pclose(cmd_pipe);
    }

    // 4. Limpeza (Remove arquivos temporários)
    unlink(src_filename);
    unlink(exe_filename);

    close(sock);
    free(socket_desc);
    pthread_exit(NULL);
}

int main(int argc, char *argv[])
{
    int sockfd, newsockfd, portno;
    socklen_t clilen;
    struct sockaddr_in serv_addr, cli_addr;

    if (argc < 2) {
        fprintf(stderr, "ERRO, nenhuma porta fornecida\n");
        exit(1);
    }

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) error("ERROR opening socket");

    int opt = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    bzero((char *)&serv_addr, sizeof(serv_addr));
    portno = atoi(argv[1]);
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(portno);

    if (bind(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0)
        error("ERROR on binding");

    listen(sockfd, 5);
    printf("Servidor de compilação rodando na porta %d...\n", portno);

    while (1) {
        clilen = sizeof(cli_addr);
        newsockfd = accept(sockfd, (struct sockaddr *)&cli_addr, &clilen);
        if (newsockfd < 0) error("ERROR on accept");

        pthread_t thread;
        int *new_sock = (int*)malloc(sizeof(int));
        *new_sock = newsockfd;

        if (pthread_create(&thread, NULL, client_handler, (void*)new_sock) < 0) {
            perror("could not create thread");
            free(new_sock);
            continue;
        }
        pthread_detach(thread);
    }
    close(sockfd);
    return 0;
}