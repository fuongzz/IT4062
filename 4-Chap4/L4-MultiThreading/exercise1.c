// Ticket selling
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

#define NSHOWS 1000
#define NTICKETS 200
#define NLOPS 100000
int tickets[NSHOWS];
pthread_mutex_t lock[NSHOWS];

void *thread_function(void *arg);

int main(){
    pthread_t thread1, thread2, thread3, thread4;

    for (int i = 0; i < NSHOWS; i++){
        tickets[i] = NTICKETS;
        pthread_mutex_init(&lock[i], NULL);
    }

    pthread_create(&thread1, NULL, thread_function, NULL);
    pthread_create(&thread2, NULL, thread_function, NULL);
    pthread_create(&thread3, NULL, thread_function, NULL);
    pthread_create(&thread4, NULL, thread_function, NULL);

    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);
    pthread_join(thread3, NULL);
    pthread_join(thread4, NULL);

    for (int i = 0; i < NSHOWS; i++)
        printf("Show %d: %d tickets left\n", i, tickets[i]);
    return 0;
}

void *thread_function(void *arg){
    for (int i = 0; i < NLOPS; i++){
        int show = rand() % NSHOWS;
        pthread_mutex_lock(&lock[show]);
        if (tickets[show] > 0)
            tickets[show]--;
        pthread_mutex_unlock(&lock[show]);
    }
    return NULL;
}
