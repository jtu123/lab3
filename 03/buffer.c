#include <stdio.h>
#include <pthread.h>
#define SIZE 3

int buf[SIZE], in, out, count;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t empty = PTHREAD_COND_INITIALIZER;
pthread_cond_t full = PTHREAD_COND_INITIALIZER;

void *produce(void *arg)
{
    int id = *(int *)arg;
    for (int i = 1; i <= 4; i++) {
        int item = (id - 1) * 4 + i;
        pthread_mutex_lock(&lock);
        while (count == SIZE)
            pthread_cond_wait(&empty, &lock);
        buf[in] = item;
        in = (in + 1) % SIZE;
        count++;
        printf("put %d   %d   %d\n", id, item, count);
        pthread_cond_signal(&full);
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

void *consume(void *arg)
{
    int id = *(int *)arg;
    for (int i = 0; i < 4; i++) {
        pthread_mutex_lock(&lock);
        while (count == 0)
            pthread_cond_wait(&full, &lock);
        int item = buf[out];
        out = (out + 1) % SIZE;
        count--;
        printf("get %d   %d   %d\n", id, item, count);
        pthread_cond_signal(&empty);
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

int main(void)
{
    pthread_t p[2], c[2];
    int id[] = {1, 2};

    for (int i = 0; i < 2; i++)
        if (pthread_create(&p[i], NULL, produce, &id[i]) != 0)
            return 1;
    for (int i = 0; i < 2; i++)
        if (pthread_create(&c[i], NULL, consume, &id[i]) != 0)
            return 1;

    for (int i = 0; i < 2; i++) {
        pthread_join(p[i], NULL);
        pthread_join(c[i], NULL);
    }
    return 0;
}
