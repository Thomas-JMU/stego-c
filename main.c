#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define HEADER_SIZE 54
#define MAGIC_STRING "STEG"
#define MAGIC_LEN 4

#define OFFSET_WIDTH     18
#define OFFSET_HEIGHT    22
#define OFFSET_BIT_DEPTH 28

int32_t read_le32(unsigned char *buf) {
    return buf[0] | (buf[1] << 8) | (buf[2] << 16) | (buf[3] << 24);
}

uint16_t read_le16(unsigned char *buf) {
    return buf[0] | (buf[1] << 8);
}

void hide_byte(unsigned char *data, char secret_char) {
    for (int i = 0; i < 8; i++) {
        data[i] = (data[i] & 0xFE) | ((secret_char >> (7 - i)) & 1);
    }
}

char extract_byte(unsigned char *data) {
    char result = 0;
    for (int i = 0; i < 8; i++) {
        result |= (data[i] & 1) << (7 - i);
    }
    return result;
}

void extract_message(unsigned char *data, size_t max_bytes) {
    size_t offset = 0;
    while (offset + 8 <= max_bytes) {
        char c = extract_byte(data + offset);
        if (c == '\0') {
            break;
        }
        putchar(c);
        offset += 8;
    }
    putchar('\n');
}

void print_usage(const char *prog) {
    fprintf(stderr, "Usage:\n");
    fprintf(stderr, "  %s -e <input.bmp> <secret message>   Encode message\n", prog);
    fprintf(stderr, "  %s -d <input.bmp>                    Decode message\n", prog);
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        print_usage(argv[0]);
        return 1;
    }

    const char *mode = argv[1];
    const char *input_file = argv[2];

    FILE *input = fopen(input_file, "rb");
    if (!input) {
        perror("Error opening input file");
        return 1;
    }

    unsigned char header[HEADER_SIZE];
    if (fread(header, 1, HEADER_SIZE, input) != HEADER_SIZE) {
        fprintf(stderr, "Error: Could not read header (file too small or corrupted)\n");
        fclose(input);
        return 1;
    }

    if (header[0] != 'B' || header[1] != 'M') {
        fprintf(stderr, "Error: Invalid BMP file (missing 'BM' signature)\n");
        fclose(input);
        return 1;
    }

    int32_t width = read_le32(header + OFFSET_WIDTH);
    int32_t height = read_le32(header + OFFSET_HEIGHT);
    uint16_t bit_depth = read_le16(header + OFFSET_BIT_DEPTH);

    if (bit_depth != 24) {
        fprintf(stderr, "Error: Only 24-bit images are supported (got %d-bit)\n", bit_depth);
        fclose(input);
        return 1;
    }

    int32_t abs_height = abs(height);
    size_t row_size = (width * 3 + 3) & ~3;
    size_t pixel_data_size = row_size * abs_height;
    unsigned char *pixel_data = malloc(pixel_data_size);
    if (!pixel_data) {
        fprintf(stderr, "Error allocating memory\n");
        fclose(input);
        return 1;
    }

    size_t bytes_read = fread(pixel_data, 1, pixel_data_size, input);
    fclose(input);

    if (bytes_read < pixel_data_size) {
        fprintf(stderr, "Warning: File appears truncated (expected %zu bytes, got %zu)\n",
                pixel_data_size, bytes_read);
    }

    if (strcmp(mode, "-e") == 0) {
        if (argc < 4) {
            fprintf(stderr, "Error: Missing secret message\n");
            print_usage(argv[0]);
            free(pixel_data);
            return 1;
        }

        const char *secret = argv[3];
        size_t secret_len = strlen(secret);
        size_t bytes_needed = (MAGIC_LEN + secret_len + 1) * 8;

        if (secret_len == 0) {
            printf("Warning: Message is empty\n");
        }

        if (bytes_needed > bytes_read) {
            fprintf(stderr, "Error: Message too long (%zu bytes needed, %zu available)\n",
                    bytes_needed, bytes_read);
            free(pixel_data);
            return 1;
        }

        size_t offset = 0;
        for (size_t i = 0; i < MAGIC_LEN; i++) {
            hide_byte(pixel_data + offset, MAGIC_STRING[i]);
            offset += 8;
        }

        for (size_t i = 0; i < secret_len; i++) {
            hide_byte(pixel_data + offset, secret[i]);
            offset += 8;
        }

        hide_byte(pixel_data + offset, '\0');

        FILE *output = fopen("hidden.bmp", "wb");
        if (!output) {
            perror("Error opening hidden.bmp");
            free(pixel_data);
            return 1;
        }

        fwrite(header, 1, HEADER_SIZE, output);
        fwrite(pixel_data, 1, bytes_read, output);
        fclose(output);

        printf("Hidden %zu characters in hidden.bmp\n", secret_len);
    }
    else if (strcmp(mode, "-d") == 0) {
        char magic[MAGIC_LEN + 1];
        for (size_t i = 0; i < MAGIC_LEN; i++) {
            magic[i] = extract_byte(pixel_data + i * 8);
        }
        magic[MAGIC_LEN] = '\0';

        if (strcmp(magic, MAGIC_STRING) != 0) {
            fprintf(stderr, "Error: No hidden message found (invalid magic)\n");
            free(pixel_data);
            return 1;
        }

        printf("Message: ");
        extract_message(pixel_data + MAGIC_LEN * 8, bytes_read - MAGIC_LEN * 8);
    }
    else {
        fprintf(stderr, "Error: Unknown mode '%s'\n", mode);
        print_usage(argv[0]);
        free(pixel_data);
        return 1;
    }

    free(pixel_data);
    return 0;
}
