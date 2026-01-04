#include <stdio.h>

void hide_byte(unsigned char *data, char secret_char) {
    for (int i = 0; i < 8; i++) {
        data[i] = (data[i] & 0xFE) | ((secret_char >> (7 - i)) & 1);
    }
}

int main() {
    unsigned char data[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    char secret = 'A';

    printf("Secret char: '%c' (0x%02X)\n", secret, secret);
    printf("Binary: 01000001\n\n");

    printf("Before hiding:\n");
    for (int i = 0; i < 8; i++) {
        printf("  data[%d] = 0x%02X (LSB = %d)\n", i, data[i], data[i] & 1);
    }

    hide_byte(data, secret);

    printf("\nAfter hiding:\n");
    for (int i = 0; i < 8; i++) {
        printf("  data[%d] = 0x%02X (LSB = %d)\n", i, data[i], data[i] & 1);
    }

    unsigned char extracted = 0;
    for (int i = 0; i < 8; i++) {
        extracted |= (data[i] & 1) << (7 - i);
    }
    printf("\nExtracted: '%c' (0x%02X)\n", extracted, extracted);

    return 0;
}
