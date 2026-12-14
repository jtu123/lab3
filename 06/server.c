#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#define LINE_SIZE (16 + 1024 + 4)  /* 닉네임, 본문, 대괄호 두 개, 공백, 줄바꿈 */

static fd_set clients;
static char line[FD_SETSIZE][LINE_SIZE];
static int used[FD_SETSIZE];

static void disconnect_client(int fd)
{
    FD_CLR(fd, &clients);
    close(fd);
    used[fd] = 0;
    puts("접속 종료");
}

static int send_all(int fd, const char *text, int length)
{
    int sent = 0;
    while (sent < length) {
        int n = send(fd, text + sent, length - sent, MSG_NOSIGNAL | MSG_DONTWAIT);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            return -1;
        sent += n;
    }
    return 0;
}

static void broadcast(int sender, int maxfd)
{
    for (int fd = 0; fd <= maxfd; fd++) {
        if (fd == sender || !FD_ISSET(fd, &clients))
            continue;
        /* 한 수신자의 송신 버퍼가 가득 차면 그 연결만 정리한다. */
        if (send_all(fd, line[sender], used[sender]) < 0)
            disconnect_client(fd);
    }
}

int main(int argc, char *argv[])
{
    char *end;
    long port = argc > 1 ? strtol(argv[1], &end, 10) : 9000;
    if (argc > 2 || port < 1 || port > 65535 || (argc > 1 && *end)) {
        fprintf(stderr, "사용법: ./server [포트]\n");
        return 1;
    }

    int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) {
        perror("socket");
        return 1;
    }
    if (server >= FD_SETSIZE) {
        fprintf(stderr, "select가 처리할 수 있는 소켓 범위를 넘었습니다.\n");
        return 1;
    }
    int on = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(port);
    if (bind(server, (struct sockaddr *)&addr, sizeof(addr)) < 0 ||
        listen(server, 10) < 0) {
        perror("bind/listen");
        return 1;
    }

    FD_ZERO(&clients);
    int maxfd = server;
    setbuf(stdout, NULL);
    printf("서버 시작 127.0.0.1:%ld\n", port);

    while (1) {
        fd_set ready = clients;
        FD_SET(server, &ready);
        if (select(maxfd + 1, &ready, NULL, NULL, NULL) < 0) {
            if (errno == EINTR)
                continue;
            perror("select");
            return 1;
        }

        if (FD_ISSET(server, &ready)) {
            int fd = accept(server, NULL, NULL);
            if (fd < 0) {
                perror("accept");
            } else if (fd >= FD_SETSIZE) {
                close(fd);
            } else {
                FD_SET(fd, &clients);
                if (fd > maxfd)
                    maxfd = fd;
                puts("접속");
            }
        }

        for (int fd = 0; fd <= maxfd; fd++) {
            if (!FD_ISSET(fd, &clients) || !FD_ISSET(fd, &ready))
                continue;

            char buf[1024];
            int n = recv(fd, buf, sizeof(buf), 0);
            if (n < 0 && errno == EINTR)
                continue;
            if (n <= 0) {
                disconnect_client(fd);
                continue;
            }

            /* TCP에서 한 문장이 나뉘거나 여러 문장이 함께 도착할 수 있다. */
            for (int i = 0; i < n; i++) {
                if (used[fd] == LINE_SIZE) {
                    disconnect_client(fd);
                    break;
                }
                line[fd][used[fd]++] = buf[i];
                if (buf[i] == '\n') {
                    broadcast(fd, maxfd);
                    used[fd] = 0;
                }
            }
        }
    }
}

