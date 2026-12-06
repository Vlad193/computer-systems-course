#include <stdio.h>
#include <stdint.h>

int main(void)
{
    uint8_t value = 255;

    printf("Before: %u\n", value);

    value++;

    printf("After value++: %u\n", value);

    uint8_t v = 254;
    printf("\n254 -> %u\n", v);
    v = 255;
    printf("255 -> %u\n", v);
    v = (uint8_t)(255 + 1);
    printf("255 + 1 -> %u\n", v);
    v = (uint8_t)(255 + 2);
    printf("255 + 2 -> %u\n", v);

    return 0;
}
