#include <stdio.h>
#include <stdlib.h>

#define N 1000000L

int main(void)
{
    long total = 0;

    for (long i = 1; i <= N; i++) {
        total += i;
    }

    long expected = N * (N + 1) / 2;

    printf("Sequential result: %ld\n", total);
    printf("Expected result:   %ld\n", expected);
    printf("Correct: %s\n", total == expected ? "YES" : "NO");

    return total == expected ? EXIT_SUCCESS : EXIT_FAILURE;
}
