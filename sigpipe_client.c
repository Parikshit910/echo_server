#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

int main(void)
{
    int sockfd;
    struct sockaddr_in servaddr;
    struct linger ling;

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(7);
    servaddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (connect(sockfd, (struct sockaddr *)&servaddr,
                sizeof(servaddr)) < 0) {
        perror("connect");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Connected to server\n");

    const char *message = "Hello from client";

    if (write(sockfd, message, strlen(message)) < 0) {
        perror("write");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Message sent. Waiting before abortive close...\n");

    /*
     * Give the server time to read the payload.
     * The server will then sleep for 5 seconds.
     */
    sleep(1);

    ling.l_onoff = 1;
    ling.l_linger = 0;

    if (setsockopt(sockfd, SOL_SOCKET, SO_LINGER,
                   &ling, sizeof(ling)) < 0) {
        perror("setsockopt");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Closing with SO_LINGER {1, 0}\n");

    close(sockfd);

    printf("Client terminated\n");
    return 0;
}