#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

// MSVC x86 has SSE2 on by default but spells the macro _M_IX86_FP (>= 2)
// instead of __SSE2__; clang/gcc spell __SSE2__. Everything else (for example
// a 64-bit build without SSE2) keeps the plain scalar loops.
#if defined(__SSE2__) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#    include <emmintrin.h>
#    define HELPER_DRAW_SSE2 1
#endif

#include "bedlam_draw.h" // ORIGINAL_GAME_WIDTH, the BIN row stride
#include "helper.h"      // read_word_with_shift, fill_buffer_with_zeros

// The image decoders of the BIN file format, ported from the ASM decoders of
// draw_IMG_in_buffer (00401E39) and draw_tile (00401471). They are shared by
// the draw_* entry points in bedlam_draw.cpp; src points at the first payload
// byte right after the image header, dst at the destination of the first
// rendered pixel. The decoders advance their own copies of both pointers.
//
// Every decoder draws into a fixed 640 byte wide buffer: successive rows start
// ORIGINAL_GAME_WIDTH bytes apart (the 0x280 stride of the original, not the
// width of the wider GAME_SCREEN_PTR buffer).
//
// Like the hot helpers in helper.h (read_word_with_shift) every decoder is inline:
// each draw_* entry point calls one decoder per image on the per frame path,
// and the definition must be in this header for bedlam_draw.cpp to inline it.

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
    // test (00401611). The SSE2 path blends 16 bytes at a time without any
    // branch (the zero pattern of sprites defeats the branch predictor); the
    // trailing width % 16 bytes stay scalar because neither buffer may be
    // read past the row: src ends at the BIN payload, dst at the screen edge.
    inline void copy_row_skipping_zeros(const uint8_t *src, uint8_t *dst, size_t width)
    {
#ifdef HELPER_DRAW_SSE2
        const __m128i zero = _mm_setzero_si128();
        size_t x = 0;
        for (; x + 16 <= width; x += 16)
        {
            const __m128i s = _mm_loadu_si128(reinterpret_cast<const __m128i *>(src + x));
            const __m128i d = _mm_loadu_si128(reinterpret_cast<const __m128i *>(dst + x));
            // 0xFF per byte where the source is zero (the pixel to keep).
            const __m128i keep = _mm_cmpeq_epi8(s, zero);
            _mm_storeu_si128(
                reinterpret_cast<__m128i *>(dst + x), _mm_or_si128(_mm_and_si128(keep, d), _mm_andnot_si128(keep, s)));
        }
        for (; x < width; x++)
        {
            if (src[x] != 0)
                dst[x] = src[x];
        }
#else
        for (size_t x = 0; x < width; x++)
        {
            if (src[x] != 0)
                dst[x] = src[x];
        }
#endif
    }
} // namespace

// Raw image (header flag bit 0 clear): width bytes per row are copied as-is.
// With transparent != 0 a zero source byte leaves the destination byte
// untouched instead of being written (00401ECE / 00401EE7).
inline void draw_image_raw(const uint8_t *src, uint8_t *dst, size_t width, int height, bool transparent)
{
    for (int row = 0; row < height; row++)
    {
        if (transparent)
            copy_row_skipping_zeros(src, dst, width);
        else
            memcpy(dst, src, width);
        src += width;
        dst += ORIGINAL_GAME_WIDTH;
    }
}

// RLE16 image (header flag bit 0 set), transparent mode: literal runs copy
// source bytes verbatim, skip runs move the destination forward without
// writing (00401F03).
inline void draw_image_rle16_transparent(const uint8_t *src, uint8_t *dst, int height)
{
    for (int row = 0; row < height; row++)
    {
        uint8_t *row_start = dst;
        while (true)
        {
            const uint16_t command = read_word_with_shift(src);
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

// RLE16 image, opaque mode: literal runs copy bytes like the transparent
// decoder (00401F48), skip runs fill the destination with zeros (00401F66).
inline void draw_image_rle16_opaque(const uint8_t *src, uint8_t *dst, int height)
{
    for (int row = 0; row < height; row++)
    {
        uint8_t *row_start = dst;
        while (true)
        {
            const uint16_t command = read_word_with_shift(src);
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

// 16 bit RLE tile (image size word 1..3), with palette: literal runs draw
// palette[source byte]; skip runs move the destination forward (00401628).
inline void draw_tile_rle16(const uint8_t *src, uint8_t *dst, int height, const uint8_t *palette)
{
    for (int row = 0; row < height; row++)
    {
        uint8_t *row_start = dst;
        while (true)
        {
            const uint16_t command = read_word_with_shift(src);
            const size_t length = command & RLE16_LENGTH_MASK;
            if (command & RLE16_SKIP)
            {
                dst += length;
            }
            else
            {
                // A zero length run still draws one pixel; the original then
                // wrapped its 32 bit counter, which does not change the
                // pixels drawn.
                size_t remaining = length;
                // Process 8 pixels per iteration
                while (remaining >= 8)
                {
                    dst[0] = palette[src[0]];
                    dst[1] = palette[src[1]];
                    dst[2] = palette[src[2]];
                    dst[3] = palette[src[3]];
                    dst[4] = palette[src[4]];
                    dst[5] = palette[src[5]];
                    dst[6] = palette[src[6]];
                    dst[7] = palette[src[7]];
                    src += 8;
                    dst += 8;
                    remaining -= 8;
                }

                // Handle the leftover 0–7 pixels; the run always draws at
                // least one pixel.
                for (size_t i = 0; i <= remaining; i++)
                {
                    *dst = palette[*src];
                    dst++;
                    src++;
                }
            }
            if (command & RLE16_END_OF_ROW)
                break;
        }
        dst = row_start + ORIGINAL_GAME_WIDTH;
    }
}

// 16 bit RLE tile without palette: literal runs copy source bytes and skip
// runs advance the destination (00401574).
inline void draw_tile_rle16_no_palette(const uint8_t *src, uint8_t *dst, int height)
{
    for (int row = 0; row < height; row++)
    {
        uint8_t *row_start = dst;
        while (true)
        {
            const uint16_t command = read_word_with_shift(src);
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

// 8 bit RLE tile (image size word >= 4), with palette: literal runs draw
// palette[source byte], length counts "length + 1" pixels (004015B6).
inline void draw_tile_rle8(const uint8_t *src, uint8_t *dst, int height, const uint8_t *palette)
{
    for (int row = 0; row < height; row++)
    {
        uint8_t *row_start = dst;
        while (true)
        {
            const uint8_t command = *src;
            src++;
            const size_t length = (command & RLE8_LENGTH_MASK) + 1;
            if (command & RLE8_SKIP)
            {
                dst += length;
            }
            else
            {
                for (size_t i = 0; i < length; i++)
                {
                    *dst = palette[*src];
                    dst++;
                    src++;
                }
            }
            if (command & RLE8_END_OF_ROW)
                break;
        }
        dst = row_start + ORIGINAL_GAME_WIDTH;
    }
}

// 8 bit RLE tile without palette: literal runs copy (length + 1) bytes
// (0040156F).
inline void draw_tile_rle8_no_palette(const uint8_t *src, uint8_t *dst, int height)
{
    for (int row = 0; row < height; row++)
    {
        uint8_t *row_start = dst;
        while (true)
        {
            const uint8_t command = *src;
            src++;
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

// Size word 0 tile: a 64x64 block stored right after the image header. Only
// non-zero bytes are written; zero pixels leave the destination untouched
// (00401604).
inline void draw_tile_plain(const uint8_t *src, uint8_t *dst)
{
    src += 4; // skip the two position words that follow the size word
    for (int row = 0; row < 64; row++)
    {
        copy_row_skipping_zeros(src, dst, 64);
        src += 64;
        dst += ORIGINAL_GAME_WIDTH;
    }
}
