#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    struct sockaddr_in addr = {0};
    char msg[100];
    int server = socket(AF_INET, SOCK_STREAM, 0);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(3490);

    if (bind(server, (struct sockaddr *)&addr, sizeof(addr)) < 0 ||
        listen(server, 1) < 0) {
        perror("server");
        return 1;
    }
    puts("waiting on port 3490");
    fflush(stdout);
    int client = accept(server, NULL, NULL);
    if (client < 0)
        return 1;

    int n;
    printf("server: ");
    while ((n = recv(client, msg, sizeof(msg), 0)) > 0) {
        fwrite(msg, 1, n, stdout);
        if (send(client, msg, n, 0) != n)
            return 1;
    }
    close(client);
    close(server);
    return n < 0;
}
