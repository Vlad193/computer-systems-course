#include <stdio.h>
#include <stdint.h>

static void print_binary(uint8_t value)
{
    for (int i = 7; i >= 0; i--) {
        printf("%u", (value >> i) & 1u);
    }
}

int main(void)
{
    int8_t signed_value = -1;
    uint8_t unsigned_value = 255;

    printf("int8_t  signed_value   = %d\n", signed_value);
    printf("uint8_t unsigned_value = %u\n", unsigned_value);

    printf("\nHex:\n");
    printf("signed_value   = 0x%02X\n", (uint8_t)signed_value);
    printf("unsigned_value = 0x%02X\n", unsigned_value);

    printf("\nBinary:\n");
    printf("signed_value   = ");
    print_binary((uint8_t)signed_value);
    printf("\nunsigned_value = ");
    print_binary(unsigned_value);
    printf("\n");

    return 0;
}
