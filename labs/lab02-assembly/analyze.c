#include <stdio.h>

int analyze(int a, int b)
{
    int result;

    if (a > b) {
        result = a - b;
    } else {
        result = a + b;
    }

    for (int i = 0; i < 3; i++) {
        result += b;
    }

    return result;
}

int main(void)
{
    printf("%d\n", analyze(10, 20));

    return 0;
}
