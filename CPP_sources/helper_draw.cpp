#include "helper_draw.h"

#include <cstddef>
#include <cstring>

#include "bedlam_draw.h" // ORIGINAL_GAME_WIDTH, the BIN row stride
#include "helper.h"

namespace
{
    // RLE16 command word (the format used for size < 4 images):
    //   bits 0..11  length of the run
    //   bit 14      last command of the row
    //   bit 15      run is a "skip" command
    constexpr uint16_t RLE16_LENGTH_MASK = 0x0FFF;
    constexpr uint16_t RLE16_END_OF_ROW = 0x4000;
    constexpr uint16_t RLE16_SKIP = 0x8000;

    // RLE8 command byte (the format used for size >= 4 images):
    //   bits 0..5   length of the run minus 1 (a zero command still draws one
    //               pixel - original quirk)
    //   bit 6       last command of the row
    //   bit 7       run is a "skip" command
    constexpr uint8_t RLE8_LENGTH_MASK = 0x3F;
    constexpr uint8_t RLE8_END_OF_ROW = 0x40;
    constexpr uint8_t RLE8_SKIP = 0x80;

    // Copies width bytes but leaves a destination byte untouched where the
    // source byte is zero, which is how the original draws transparent pixels
    // (00401ED0). The plain 64x64 tile of draw_tile uses the same per pixel
    // test (00401611).
    void copy_row_skipping_zeros(const uint8_t *src, uint8_t *dst, size_t width)
    {
        for (size_t x = 0; x < width; ++x)
        {
            if (src[x] != 0)
                dst[x] = src[x];
        }
    }
} // namespace

void draw_image_raw(const uint8_t *src, uint8_t *dst, size_t width, int height, bool transparent)
{
    for (int row = 0; row < height; ++row)
    {
        if (transparent)
            copy_row_skipping_zeros(src, dst, width);
        else
            memcpy(dst, src, width);
        src += width;
        dst += ORIGINAL_GAME_WIDTH;
    }
}

void draw_image_rle16_transparent(const uint8_t *src, uint8_t *dst, int height)
{
    for (int row = 0; row < height; ++row)
    {
        uint8_t *row_start = dst;
        while (true)
        {
            const uint16_t command = read_header_word(src);
            const size_t length = command & RLE16_LENGTH_MASK;
            if (command & RLE16_SKIP)
            {
                dst += length;
            }
            else
            {
                // The original copies length / 2 words and, for an odd length,
                // one more byte (00401F04), i.e. the whole run verbatim.
                memcpy(dst, src, length);
                src += length;
                dst += length;
            }
            if (command & RLE16_END_OF_ROW)
                break;
        }
        dst = row_start + ORIGINAL_GAME_WIDTH;
    }
}

void draw_image_rle16_opaque(const uint8_t *src, uint8_t *dst, int height)
{
    for (int row = 0; row < height; ++row)
    {
        uint8_t *row_start = dst;
        while (true)
        {
            const uint16_t command = read_header_word(src);
            const size_t length = command & RLE16_LENGTH_MASK;
            if (command & RLE16_SKIP)
            {
                fill_buffer_with_zeros(dst, length);
            }
            else
            {
                memcpy(dst, src, length);
                src += length;
                dst += length;
            }
            if (command & RLE16_END_OF_ROW)
                break;
        }
        dst = row_start + ORIGINAL_GAME_WIDTH;
    }
}

void draw_tile_rle16(const uint8_t *src, uint8_t *dst, int height, const uint8_t *palette)
{
    for (int row = 0; row < height; ++row)
    {
        uint8_t *row_start = dst;
        while (true)
        {
            const uint16_t command = read_header_word(src);
            const int length = command & RLE16_LENGTH_MASK;
            if (command & RLE16_SKIP)
            {
                dst += length;
            }
            else
            {
                // do/while quirk of the original dec ecx / jnz (00401644): a
                // zero length run still draws one pixel and then wraps the 32
                // bit counter.
                uint32_t remaining = static_cast<uint32_t>(length);
                do
                {
                    *dst++ = palette[*src++];
                } while (--remaining != 0);
            }
            if (command & RLE16_END_OF_ROW)
                break;
        }
        dst = row_start + ORIGINAL_GAME_WIDTH;
    }
}

void draw_tile_rle16_no_palette(const uint8_t *src, uint8_t *dst, int height)
{
    for (int row = 0; row < height; ++row)
    {
        uint8_t *row_start = dst;
        while (true)
        {
            const uint16_t command = read_header_word(src);
            const size_t length = command & RLE16_LENGTH_MASK;
            if (command & RLE16_SKIP)
            {
                dst += length;
            }
            else
            {
                // The original copies a byte, a word and dwords depending on
                // the low bits of length (00401574), i.e. length bytes exactly.
                memcpy(dst, src, length);
                src += length;
                dst += length;
            }
            if (command & RLE16_END_OF_ROW)
                break;
        }
        dst = row_start + ORIGINAL_GAME_WIDTH;
    }
}

void draw_tile_rle8(const uint8_t *src, uint8_t *dst, int height, const uint8_t *palette)
{
    for (int row = 0; row < height; ++row)
    {
        uint8_t *row_start = dst;
        while (true)
        {
            const uint8_t command = *src++;
            const int length = (command & RLE8_LENGTH_MASK) + 1;
            if (command & RLE8_SKIP)
            {
                dst += length;
            }
            else
            {
                for (int i = 0; i < length; ++i)
                    *dst++ = palette[*src++];
            }
            if (command & RLE8_END_OF_ROW)
                break;
        }
        dst = row_start + ORIGINAL_GAME_WIDTH;
    }
}

void draw_tile_rle8_no_palette(const uint8_t *src, uint8_t *dst, int height)
{
    for (int row = 0; row < height; ++row)
    {
        uint8_t *row_start = dst;
        while (true)
        {
            const uint8_t command = *src++;
            const size_t length = (command & RLE8_LENGTH_MASK) + 1;
            if (command & RLE8_SKIP)
            {
                dst += length;
            }
            else
            {
                memcpy(dst, src, length);
                src += length;
                dst += length;
            }
            if (command & RLE8_END_OF_ROW)
                break;
        }
        dst = row_start + ORIGINAL_GAME_WIDTH;
    }
}

void draw_tile_plain(const uint8_t *src, uint8_t *dst)
{
    src += 4; // skip the two position words that follow the size word
    for (int row = 0; row < 64; ++row)
    {
        copy_row_skipping_zeros(src, dst, 64);
        src += 64;
        dst += ORIGINAL_GAME_WIDTH;
    }
}
