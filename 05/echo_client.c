#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main(void)
{
    struct sockaddr_in addr = {0};
    char msg[100];
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons(3490);

    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect");
        return 1;
    }
    if (fgets(msg, sizeof(msg), stdin) == NULL)
        return 1;
    int len = strlen(msg);
    if (send(sock, msg, len, 0) != len)
        return 1;

    printf("client: ");
    while (len > 0) {
        int n = recv(sock, msg, len, 0);
        if (n <= 0)
            return 1;
        fwrite(msg, 1, n, stdout);
        len -= n;
    }
    close(sock);
    return 0;
}
