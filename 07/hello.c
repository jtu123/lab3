#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char data[256] = {0};
    char *method = getenv("REQUEST_METHOD");
    if (method == NULL)
        return 1;

    printf("Content-Type: text/plain; charset=UTF-8\r\n\r\n");
    if (strcmp(method, "GET") == 0) {
        printf("GET: %s\n", getenv("QUERY_STRING"));
    } else {
        int len = atoi(getenv("CONTENT_LENGTH"));
        if (len < 0 || len > 255)
            return 1;
        if (fread(data, 1, len, stdin) != (size_t)len)
            return 1;
        printf("POST: %s\n", data);
    }
    return 0;
}
