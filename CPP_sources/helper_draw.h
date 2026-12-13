#pragma once
#include <stdint.h>

// The image decoders of the BIN file format, ported from the ASM decoders of
// draw_IMG_in_buffer (00401E39) and draw_tile (00401471). They are shared by
// the draw_* entry points in bedlam_draw.cpp; src points at the first payload
// byte right after the image header, dst at the destination of the first
// rendered pixel. The decoders advance their own copies of both pointers.
//
// Every decoder draws into a fixed 640 byte wide buffer: successive rows start
// this many bytes apart (the 0x280 stride of the original, not the width of the
// wider GAME_SCREEN_PTR buffer).
constexpr int BIN_ROW_STRIDE = 640;

// Resolves the offset table entry of image image_number into the start of its
// header. The 16 bit image count at the beginning of a BIN file is followed by
// one 32 bit offset per image, stored relative to the entry itself (00401E44).
const uint8_t *find_bin_image(const uint8_t *bin_ptr, int32_t image_number);

// Raw image (header flag bit 0 clear): width bytes per row are copied as-is.
// With transparent != 0 a zero source byte leaves the destination byte
// untouched instead of being written (00401ECE / 00401EE7).
void draw_image_raw(const uint8_t *src, uint8_t *dst, int width, int height, bool transparent);

// RLE16 image (header flag bit 0 set), transparent mode: literal runs copy
// source bytes verbatim, skip runs move the destination forward without
// writing (00401F03).
void draw_image_rle16_transparent(const uint8_t *src, uint8_t *dst, int height);

// RLE16 image, opaque mode: literal runs copy bytes like the transparent
// decoder (00401F48), skip runs fill the destination with zeros (00401F66).
void draw_image_rle16_opaque(const uint8_t *src, uint8_t *dst, int height);

// 16 bit RLE tile (image size word 1..3), with palette: literal runs draw
// palette[source byte]; skip runs move the destination forward (00401628).
void draw_tile_rle16(const uint8_t *src, uint8_t *dst, int height, const uint8_t *palette);

// 16 bit RLE tile without palette: literal runs copy source bytes and skip
// runs advance the destination (00401574).
void draw_tile_rle16_no_palette(const uint8_t *src, uint8_t *dst, int height);

// 8 bit RLE tile (image size word >= 4), with palette: literal runs draw
// palette[source byte], length counts "length + 1" pixels (004015B6).
void draw_tile_rle8(const uint8_t *src, uint8_t *dst, int height, const uint8_t *palette);

// 8 bit RLE tile without palette: literal runs copy (length + 1) bytes
// (0040156F).
void draw_tile_rle8_no_palette(const uint8_t *src, uint8_t *dst, int height);

// Size word 0 tile: a 64x64 block stored right after the image header. Only
// non-zero bytes are written; zero pixels leave the destination untouched
// (00401604).
void draw_tile_plain(const uint8_t *src, uint8_t *dst);
