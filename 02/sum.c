#include <stdio.h>
#include <pthread.h>

typedef struct {
    int start, end, sum;
} Range;

void *add(void *arg)
{
    Range *r = arg;
    for (int i = r->start; i <= r->end; i++)
        r->sum += i;
    return NULL;
}

int main(void)
{
    pthread_t t[2];
    Range r[2] = {{1, 5, 0}, {6, 10, 0}};

    for (int i = 0; i < 2; i++)
        if (pthread_create(&t[i], NULL, add, &r[i]) != 0)
            return 1;

    for (int i = 0; i < 2; i++) {
        pthread_join(t[i], NULL);
        printf("%d ~ %d = %d\n", r[i].start, r[i].end, r[i].sum);
    }
    printf("total = %d\n", r[0].sum + r[1].sum);
    return 0;
}
