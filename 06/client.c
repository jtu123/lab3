#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#define MAX_NAME 16
#define MAX_TEXT 1024

static int send_all(int fd, const char *text, int length)
{
    int sent = 0;
    while (sent < length) {
        int n = send(fd, text + sent, length - sent, MSG_NOSIGNAL);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            return -1;
        sent += n;
    }
    return 0;
}

int main(int argc, char *argv[])
{
    const char *name = argc > 1 ? argv[1] : "KJH";
    char *end;
    long port = argc > 2 ? strtol(argv[2], &end, 10) : 9000;
    if (argc > 3 || port < 1 || port > 65535 || (argc > 2 && *end)) {
        fprintf(stderr, "사용법: ./client [닉네임] [포트]\n");
        return 1;
    }
    if (strlen(name) > MAX_NAME || strspn(name, " ") == strlen(name) ||
        strpbrk(name, "\t\r\n[]")) {
        fprintf(stderr, "닉네임은 1~16바이트로 입력하세요.\n");
        return 1;
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }
    if (sock >= FD_SETSIZE) {
        fprintf(stderr, "select가 처리할 수 있는 소켓 범위를 넘었습니다.\n");
        return 1;
    }
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(port);
    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect");
        return 1;
    }

    setbuf(stdin, NULL);
    setbuf(stdout, NULL);
    printf("%s 접속 완료\n", name);

    while (1) {
        /* 입력을 기다리는 동안에도 상대방의 글을 받을 수 있다. */
        fd_set ready;
        FD_ZERO(&ready);
        FD_SET(STDIN_FILENO, &ready);
        FD_SET(sock, &ready);
        if (select(sock + 1, &ready, NULL, NULL, NULL) < 0) {
            if (errno == EINTR)
                continue;
            perror("select");
            return 1;
        }

        if (FD_ISSET(sock, &ready)) {
            char buf[1024];
            int n = recv(sock, buf, sizeof(buf), 0);
            if (n < 0 && errno == EINTR)
                continue;
            if (n < 0) {
                perror("recv");
                return 1;
            }
            if (n == 0)
                break;
            fwrite(buf, 1, n, stdout);
        }

        if (FD_ISSET(STDIN_FILENO, &ready)) {
            char text[MAX_TEXT + 2];
            if (fgets(text, sizeof(text), stdin) == NULL)
                break;
            text[strcspn(text, "\n")] = '\0';
            if (strlen(text) > MAX_TEXT) {
                int ch;
                while ((ch = getchar()) != '\n' && ch != EOF)
                    ;
                fprintf(stderr, "한 줄은 1024바이트까지 입력하세요.\n");
                continue;
            }
            if (text[0] == '\0')
                continue;

            char line[MAX_NAME + MAX_TEXT + 5];
            int length = snprintf(line, sizeof(line), "[%s] %s\n", name, text);
            if (send_all(sock, line, length) < 0) {
                perror("send");
                return 1;
            }
        }
    }
    close(sock);
    return 0;
}

