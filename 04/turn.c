#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

int turn = 0;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t next = PTHREAD_COND_INITIALIZER;

void *print_msg(void *arg)
{
    int me = *(int *)arg;
    for (int i = 0; i < 3; i++) {
        pthread_mutex_lock(&lock);
        while (turn != me)
            pthread_cond_wait(&next, &lock);
        pthread_mutex_unlock(&lock);

        sleep(1);
        puts(me == 0 ? "hello child" : "hello parent");
        fflush(stdout);

        pthread_mutex_lock(&lock);
        turn = 1 - turn;
        pthread_cond_signal(&next);
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

int main(void)
{
    pthread_t t;
    int parent = 0, child = 1;

    if (pthread_create(&t, NULL, print_msg, &child) != 0)
        return 1;
    print_msg(&parent);
    pthread_join(t, NULL);
    return 0;
}
