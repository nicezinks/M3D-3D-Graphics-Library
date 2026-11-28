#include "m3d.h"
#include <ctype.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define M3D_IMAGE_MAX_DIMENSION 16384u
#define M3D_IMAGE_MAX_PIXELS 16777216u
#define M3D_IMAGE_MAX_BYTES (256u * 1024u * 1024u)

static M3D_Status image_error(M3D_Status status, const char *message) {
    m3d_set_last_error(message);
    return status;
}

static uint16_t image_read_u16(const unsigned char *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t image_read_u32(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int image_read_exact(FILE *file, void *buffer, size_t bytes) {
    return fread(buffer, 1, bytes, file) == bytes;
}

static M3D_Status image_load_bmp(FILE *file, M3D_Texture **out_texture) {
    unsigned char header[54];
    uint32_t data_offset, dib_size, width, height, bits, compression;
    int32_t signed_width, signed_height;
    uint64_t row_size, image_size, pixel_count;
    unsigned char *row = NULL;
    uint32_t *pixels = NULL;
    uint32_t y, x;
    M3D_Status status;
    if (!image_read_exact(file, header, sizeof(header)) || header[0] != 'B' || header[1] != 'M')
        return image_error(M3D_ERROR_CORRUPT_DATA, "texture_load: invalid BMP header");
    data_offset = image_read_u32(header + 10);
    dib_size = image_read_u32(header + 14);
    signed_width = (int32_t)image_read_u32(header + 18);
    signed_height = (int32_t)image_read_u32(header + 22);
    bits = image_read_u16(header + 28);
    compression = image_read_u32(header + 30);
    if (dib_size < 40u || signed_width <= 0 || signed_height == 0 || signed_height == INT32_MIN ||
        image_read_u16(header + 26) != 1u || (bits != 24u && bits != 32u) || compression != 0u ||
        data_offset < 54u)
        return image_error(M3D_ERROR_UNSUPPORTED,
                           "texture_load: BMP must be uncompressed 24-bit or 32-bit RGB");
    width = (uint32_t)signed_width;
    height = (uint32_t)(signed_height < 0 ? -signed_height : signed_height);
    pixel_count = (uint64_t)width * height;
    row_size = (((uint64_t)width * bits + 31u) / 32u) * 4u;
    image_size = row_size * height;
    if (width > M3D_IMAGE_MAX_DIMENSION || height > M3D_IMAGE_MAX_DIMENSION ||
        pixel_count > M3D_IMAGE_MAX_PIXELS || image_size > M3D_IMAGE_MAX_BYTES ||
        row_size > SIZE_MAX || image_size > SIZE_MAX)
        return image_error(M3D_ERROR_OUT_OF_RANGE, "texture_load: BMP dimensions exceed limits");
    row = (unsigned char *)malloc((size_t)row_size);
    pixels = (uint32_t *)malloc((size_t)pixel_count * sizeof(*pixels));
    if (!row || !pixels) {
        free(row);
        free(pixels);
        return image_error(M3D_ERROR_OUT_OF_MEMORY, "texture_load: BMP allocation failed");
    }
    if (fseek(file, (long)data_offset, SEEK_SET) != 0) {
        free(row);
        free(pixels);
        return image_error(M3D_ERROR_IO, "texture_load: could not seek to BMP pixels");
    }
    for (y = 0; y < height; ++y) {
        uint32_t target_y = signed_height > 0 ? height - 1u - y : y;
        if (!image_read_exact(file, row, (size_t)row_size)) {
            free(row);
            free(pixels);
            return image_error(M3D_ERROR_CORRUPT_DATA, "texture_load: truncated BMP pixel data");
        }
        for (x = 0; x < width; ++x) {
            const unsigned char *src = row + (size_t)x * (bits / 8u);
            uint32_t blue = src[0], green = src[1], red = src[2];
            uint32_t alpha = bits == 32u && src[3] != 0u ? src[3] : 255u;
            pixels[(size_t)target_y * width + x] = M3D_COLOR_ARGB(alpha, red, green, blue);
        }
    }
    status = m3d_texture_create(width, height, pixels, out_texture);
    free(row);
    free(pixels);
    return status;
}

static int ppm_token(FILE *file, char *token, size_t capacity) {
    int ch;
    size_t length = 0;
    do {
        ch = fgetc(file);
        if (ch == '#') {
            do {
                ch = fgetc(file);
            } while (ch != '\n' && ch != EOF);
        }
    } while (ch != EOF && isspace((unsigned char)ch));
    if (ch == EOF)
        return 0;
    do {
        if (length + 1u >= capacity)
            return 0;
        token[length++] = (char)ch;
        ch = fgetc(file);
    } while (ch != EOF && !isspace((unsigned char)ch) && ch != '#');
    if (ch == '#') {
        do {
            ch = fgetc(file);
        } while (ch != '\n' && ch != EOF);
    }
    if (ch == '\r') {
        int next = fgetc(file);
        if (next != '\n' && next != EOF)
            (void)ungetc(next, file);
    }
    token[length] = '\0';
    return 1;
}

static int parse_u32_token(FILE *file, uint32_t *value) {
    char token[32];
    char *end;
    unsigned long parsed;
    if (!ppm_token(file, token, sizeof(token)))
        return 0;
    parsed = strtoul(token, &end, 10);
    if (end == token || *end != '\0' || parsed > UINT32_MAX)
        return 0;
    *value = (uint32_t)parsed;
    return 1;
}

static M3D_Status image_load_ppm(FILE *file, M3D_Texture **out_texture) {
    uint32_t width, height, maximum;
    uint64_t count;
    unsigned char *rgb = NULL;
    uint32_t *pixels = NULL;
    uint32_t i;
    M3D_Status status;
    char magic[8];
    if (!ppm_token(file, magic, sizeof(magic)) || strcmp(magic, "P6") != 0 ||
        !parse_u32_token(file, &width) || !parse_u32_token(file, &height) ||
        !parse_u32_token(file, &maximum))
        return image_error(M3D_ERROR_UNSUPPORTED, "texture_load: only binary PPM P6 is supported");
    if (width == 0u || height == 0u || maximum != 255u)
        return image_error(M3D_ERROR_UNSUPPORTED, "texture_load: PPM requires positive size and max value 255");
    count = (uint64_t)width * height;
    if (width > M3D_IMAGE_MAX_DIMENSION || height > M3D_IMAGE_MAX_DIMENSION ||
        count > M3D_IMAGE_MAX_PIXELS || count * 3u > M3D_IMAGE_MAX_BYTES)
        return image_error(M3D_ERROR_OUT_OF_RANGE, "texture_load: PPM dimensions exceed limits");
    rgb = (unsigned char *)malloc((size_t)count * 3u);
    pixels = (uint32_t *)malloc((size_t)count * sizeof(*pixels));
    if (!rgb || !pixels) {
        free(rgb);
        free(pixels);
        return image_error(M3D_ERROR_OUT_OF_MEMORY, "texture_load: PPM allocation failed");
    }
    if (!image_read_exact(file, rgb, (size_t)count * 3u)) {
        free(rgb);
        free(pixels);
        return image_error(M3D_ERROR_CORRUPT_DATA, "texture_load: truncated PPM pixel data");
    }
    for (i = 0; i < (uint32_t)count; ++i) {
        const unsigned char *src = rgb + (size_t)i * 3u;
        pixels[i] = M3D_COLOR_RGB(src[0], src[1], src[2]);
    }
    status = m3d_texture_create(width, height, pixels, out_texture);
    free(rgb);
    free(pixels);
    return status;
}

M3D_Status m3d_texture_load(const char *path, M3D_Texture **out_texture) {
    FILE *file;
    unsigned char signature[2];
    M3D_Status status;
    if (!out_texture)
        return image_error(M3D_ERROR_INVALID_ARGUMENT, "texture_load: output pointer is required");
    *out_texture = NULL;
    if (!path || !path[0])
        return image_error(M3D_ERROR_INVALID_ARGUMENT, "texture_load: path is required");
    file = fopen(path, "rb");
    if (!file)
        return image_error(M3D_ERROR_IO, "texture_load: could not open image file");
    if (!image_read_exact(file, signature, sizeof(signature))) {
        fclose(file);
        return image_error(M3D_ERROR_CORRUPT_DATA, "texture_load: image file is empty or truncated");
    }
    (void)fseek(file, 0, SEEK_SET);
    if (signature[0] == 'B' && signature[1] == 'M')
        status = image_load_bmp(file, out_texture);
    else
        status = image_load_ppm(file, out_texture);
    fclose(file);
    return status;
}
