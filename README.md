# stego-c

A command-line LSB (Least Significant Bit) steganography tool for hiding secret messages in 24-bit BMP images.

## Features

- **LSB Encoding**: Hides data in the least significant bit of each color byte, making changes imperceptible to the human eye
- **Magic String Validation**: Uses a "STEG" signature to verify if an image contains a hidden message
- **24-bit BMP Support**: Works with uncompressed 24-bit bitmap images
- **Error Handling**: Validates BMP format, file integrity, and message capacity

## Usage

### Compile

```bash
gcc main.c -o stego
```

### Encode a Message

```bash
./stego -e <input.bmp> "<secret message>"
```

Example:
```bash
./stego -e photo.bmp "Meet me at midnight"
# Output: Hidden 19 characters in hidden.bmp
```

### Decode a Message

```bash
./stego -d <input.bmp>
```

Example:
```bash
./stego -d hidden.bmp
# Output: Message: Meet me at midnight
```

## How LSB Steganography Works

Each pixel in a 24-bit BMP has 3 color channels (Red, Green, Blue), each stored as 1 byte (0-255). The **least significant bit** of each byte has minimal impact on the visible color.

### Hiding a Bit

To hide a bit in an image byte:

```c
image_byte = (image_byte & 0xFE) | secret_bit;
```

| Operation | Binary | Purpose |
|-----------|--------|---------|
| `image_byte & 0xFE` | `& 11111110` | Clear the LSB |
| `\| secret_bit` | `\| 0000000X` | Set LSB to secret bit |

### Example: Hiding 'A' (ASCII 65 = 01000001)

| Image Byte | Original | After Hiding | Hidden Bit |
|------------|----------|--------------|------------|
| Byte 0 | 11111111 | 1111111**0** | 0 |
| Byte 1 | 11111111 | 1111111**1** | 1 |
| Byte 2 | 11111111 | 1111111**0** | 0 |
| Byte 3 | 11111111 | 1111111**0** | 0 |
| Byte 4 | 11111111 | 1111111**0** | 0 |
| Byte 5 | 11111111 | 1111111**0** | 0 |
| Byte 6 | 11111111 | 1111111**0** | 0 |
| Byte 7 | 11111111 | 1111111**1** | 1 |

Each character requires 8 image bytes. A 200x200 image has 120,000 bytes of pixel data, enough to hide ~15,000 characters.

### Extracting a Bit

To extract hidden data:

```c
secret_bit = image_byte & 1;
```

Reassemble 8 bits into a character:
```c
char c = 0;
for (int i = 0; i < 8; i++) {
    c |= (data[i] & 1) << (7 - i);
}
```

## Data Format

Hidden data is structured as:

```
[STEG][message][null]
  4      N       1    bytes
```

- **STEG**: Magic string to identify encoded images
- **message**: The secret message
- **null**: Terminator byte (0x00)

## Limitations

- Only supports 24-bit uncompressed BMP files
- Message length limited by image size: `max_chars = (width * height * 3) / 8 - 5`
- Modifying the image (resizing, compression, format conversion) will destroy the hidden data
