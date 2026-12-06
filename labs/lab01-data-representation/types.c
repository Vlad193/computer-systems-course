#include <stdio.h>

int main(void)
{
    printf("%-12s %2zu bytes %3zu bits\n", "char",      sizeof(char),      sizeof(char) * 8);
    printf("%-12s %2zu bytes %3zu bits\n", "short",     sizeof(short),     sizeof(short) * 8);
    printf("%-12s %2zu bytes %3zu bits\n", "int",       sizeof(int),       sizeof(int) * 8);
    printf("%-12s %2zu bytes %3zu bits\n", "long",      sizeof(long),      sizeof(long) * 8);
    printf("%-12s %2zu bytes %3zu bits\n", "long long", sizeof(long long), sizeof(long long) * 8);
    printf("%-12s %2zu bytes %3zu bits\n", "float",     sizeof(float),     sizeof(float) * 8);
    printf("%-12s %2zu bytes %3zu bits\n", "double",    sizeof(double),    sizeof(double) * 8);
    printf("%-12s %2zu bytes %3zu bits\n", "void *",    sizeof(void *),    sizeof(void *) * 8);

    return 0;
}
