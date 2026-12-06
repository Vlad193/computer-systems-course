#include <stdio.h>
#include <stdint.h>

static void print_binary(unsigned char value)
{
    for (int i = 7; i >= 0; i--) {
        printf("%u", (value >> i) & 1u);
    }
}

static void inspect_byte(void)
{
    unsigned int input;

    printf("Enter value (0-255): ");
    if (scanf("%u", &input) != 1 || input > 255) {
        fprintf(stderr, "Invalid value: expected an integer in range 0-255\n");
        return;
    }

    unsigned char value = (unsigned char)input;

    printf("\nDecimal:      %u\n", value);
    printf("Hexadecimal:  0x%02X\n", value);
    printf("Binary:       ");
    print_binary(value);
    printf("\n");

    if (value >= 32 && value <= 126) {
        printf("Character:    %c\n", value);
    }
}

static void inspect_word(void)
{
    uint32_t value = 0x12345678;
    unsigned char *p = (unsigned char *)&value;

    printf("Value: 0x%08X\n\n", value);
    printf("Size: %zu bytes\n\n", sizeof(value));

    printf("Memory:\n");
    for (size_t i = 0; i < sizeof(value); i++) {
        printf("byte %zu: 0x%02X\n", i, p[i]);
    }

    printf("\nByte order: %s\n", p[0] == 0x78 ? "Little-endian" : "Big-endian");
}

int main(void)
{
    inspect_byte();

    printf("\n--- 32-bit value ---\n");
    inspect_word();

    return 0;
}
