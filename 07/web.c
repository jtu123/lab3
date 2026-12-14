#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <libgen.h>
#include <arpa/inet.h>
#include <sys/wait.h>

void reply(const char *status, const char *text)
{
    printf("HTTP/1.0 %s\r\nContent-Type: text/plain\r\n", status);
    printf("Content-Length: %zu\r\n\r\n%s\n", strlen(text) + 1, text);
}

void request(void)
{
    char line[4096], method[12], path[256], size[16] = "0";

    /* CGI가 읽을 POST 본문을 미리 읽지 않도록 한다. */
    setbuf(stdin, NULL);
    if (!fgets(line, sizeof(line), stdin) ||
        sscanf(line, "%11s %255s", method, path) != 2) {
        reply("400 Bad Request", "400");
        return;
    }
    while (fgets(line, sizeof(line), stdin)) {
        if (strcmp(line, "\r\n") == 0)
            break;
        if (strncasecmp(line, "Content-Length:", 15) == 0)
            sscanf(line + 15, "%15s", size);
    }

    char *query = strchr(path, '?');
    if (query != NULL) {
        *query = '\0';
        query++;
    }
    long length = atol(size);
    if (strcmp(method, "GET") != 0 && strcmp(method, "POST") != 0)
        reply("405 Method Not Allowed", "405");
    else if (strcmp(method, "GET") == 0 && strcmp(path, "/") == 0)
        reply("200 OK", "Lab3 web server");
    else if (strcmp(path, "/cgi-bin/hello") != 0)
        reply("404 Not Found", "404");
    else if (length < 0 || length > 255)
        reply("413 Content Too Large", "413");
    else if (access("./hello", X_OK) != 0)
        reply("500 Server Error", "500");
    else {
        setenv("REQUEST_METHOD", method, 1);
        setenv("QUERY_STRING", query ? query : "", 1);
        setenv("CONTENT_LENGTH", size, 1);
        printf("HTTP/1.0 200 OK\r\n");
        fflush(stdout);
        execl("./hello", "hello", (char *)NULL);
    }
}

int main(int argc, char *argv[])
{
    if (argc < 1 || chdir(dirname(argv[0])) < 0)
        return 1;
    int server = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    int yes = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    if (bind(server, (struct sockaddr *)&addr, sizeof(addr)) < 0 ||
        listen(server, 5) < 0) {
        perror("server");
        return 1;
    }
    puts("http://127.0.0.1:8080");
    fflush(stdout);

    while (1) {
        int fd = accept(server, NULL, NULL);
        if (fd < 0)
            break;
        pid_t pid = fork();
        if (pid == 0) {
            close(server);
            /* 소켓으로 요청을 읽고 응답을 보낸다. */
            dup2(fd, STDIN_FILENO);
            dup2(fd, STDOUT_FILENO);
            close(fd);
            request();
            return 0;
        }
        if (pid < 0)
            dprintf(fd, "HTTP/1.0 500 Server Error\r\n\r\n500\n");
        else
            waitpid(pid, NULL, 0);
        shutdown(fd, SHUT_WR);
        close(fd);
    }
    close(server);
    return 0;
}
