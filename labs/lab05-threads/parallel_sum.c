#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#define THREAD_COUNT 4
#define N 1000000L

typedef struct {
    long start;
    long end;
    long result;
} Task;

void *calculate_sum(void *arg)
{
    Task *task = arg;
    long sum = 0;

    for (long i = task->start;
         i <= task->end;
         i++) {
        sum += i;
    }

    task->result = sum;

    return NULL;
}

int main(void)
{
    pthread_t threads[THREAD_COUNT];
    Task tasks[THREAD_COUNT];
    long chunk = N / THREAD_COUNT;

    for (int i = 0; i < THREAD_COUNT; i++) {
        tasks[i].start = i * chunk + 1;
        tasks[i].end = (i == THREAD_COUNT - 1) ? N : (i + 1) * chunk;
        tasks[i].result = 0;

        if (pthread_create(&threads[i], NULL, calculate_sum, &tasks[i]) != 0) {
            fprintf(stderr, "pthread_create failed\n");
            return EXIT_FAILURE;
        }
    }

    long total = 0;

    for (int i = 0; i < THREAD_COUNT; i++) {
        pthread_join(threads[i], NULL);
        total += tasks[i].result;
        printf("Thread %d: %ld\n", i + 1, tasks[i].result);
    }

    long expected = N * (N + 1) / 2;

    printf("Parallel result: %ld\n", total);
    printf("Expected result: %ld\n", expected);
    printf("Correct: %s\n", total == expected ? "YES" : "NO");

    return total == expected ? EXIT_SUCCESS : EXIT_FAILURE;
}
