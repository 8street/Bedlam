#pragma once
#include <cstdint>

// This defines here not need to modify

#define ORIGINAL_GAME_WIDTH 640
#define ORIGINAL_GAME_HEIGHT 480

#define SIDEBAR_WIDTH 160
#define SIDEBAR_HEIGHT 480

#define TILE_WIDTH 64
#define TILE_HEIGHT 32

#define MAP_WIDTH 480
#define MAP_HEIGHT 480

// Index8 buffer 640*480 with sidebar on right side. Should be in original resolution
extern "C" uint8_t *SIDEBAR_BUFFER_PTR;
// Index8 buffer 640*480 with map on left side. Should be in original resolution
extern "C" uint8_t *MAP_BUFFER_PTR;
// Index8 buffer game_x*game_y with visible screen data
extern "C" uint8_t *SCREEN_BUFFER_PTR;
// Index8 buffer (game_x+dx)*(game_y+dy)
// Game render sprites in this buffer in game level then copy this buffer to screen to avoid black holes on the edge
extern "C" uint8_t *GAME_SCREEN_PTR;

extern "C" volatile int32_t GAME_SCREEN_WIDTH;
extern "C" volatile int32_t GAME_SCREEN_SIZE;
extern "C" volatile int32_t LIMIT_GAME_SCREEN_WIDTH;
extern "C" volatile int32_t LIMIT_GAME_SCREEN_HEIGHT;

extern "C" volatile uint32_t SCREEN_SURFACE_WIDTH;
extern "C" volatile uint32_t SCREEN_SURFACE_HEIGHT;

extern "C" int32_t VETRICAL_TILE_LEVEL_OFFSET;
extern "C" int32_t NUM_TILES_X;
extern "C" int32_t NUM_TILES_Y;
extern "C" int32_t NOT_VISIBLE_TILES_X;
extern "C" int32_t NOT_VISIBLE_TILES_Y;
extern "C" int32_t TILES_START_POS_X;
extern "C" int32_t TILES_START_POS_Y;
extern "C" uint32_t *Z_BUFFER_PTR;

extern int32_t DISPLACE_SCREEN_X;
extern int32_t DISPLACE_SCREEN_Y;

// Displace vertical robot origin for correct robot top part angle depending on mouse position
extern "C" int32_t DISPLACE_ROBOT_ORIGIN_Y;

extern "C" int32_t SIDEBAR_START_POS_X;

extern "C" void clear_screen();
extern "C" void copy_buffer_to_screen_and_unlock(uint8_t *buffer);
extern "C" void redraw();
extern "C" int unlock_surface_and_wait(int time_to_waiting);
extern "C" void redraw_copy_buff_to_screen_and_unlock(uint8_t *screen_buf);
extern "C" void draw_map_and_game_screen();
extern "C" void copy_screen_to_buffer(uint8_t *buffer_ptr);
extern "C" void get_screen_buffer_ptr();
extern "C" void correct_screen_pos();
extern "C" void unlock_screen_surface();

// 00401E39 draw_IMG_in_buffer: decodes image image_number from a BIN file into
// a fixed 640 byte wide buffer at (y_pos, x_pos); rows are a hardcoded 640
// bytes apart (the 0x280 stride of the original, not GAME_SCREEN_WIDTH). IDA
// names the third usercall argument (ecx) x_pos and the fourth (ebx) y_pos,
// but the code multiplies ecx by the row stride and adds ebx as the column,
// so the parameter order below follows the actual behaviour. When the header
// flag bit 1 is set, the image is drawn at
// y_pos + delta_y / x_pos + delta_x instead.
// bedlam.asm calls this through the draw_IMG_in_buffer_ wrapper that converts
// the original Watcom register arguments to this cdecl signature; the ASM body
// was ported here and removed from bedlam.asm.
extern "C" void draw_IMG_in_buffer(
    int32_t image_number, int16_t transparent, int32_t y_pos, int32_t x_pos, uint8_t *buffer, const uint8_t *bin_ptr);

// 00401471 draw_tile: decodes image img_num from a BIN file onto the screen at
// screen_pos; rows are the same hardcoded 640 bytes apart. The image size word
// selects the payload format:
//   0      64x64 raw tile (header is 6 bytes)
//   1..3   16 bit RLE tile (header: y, x, width, height)
//   >= 4   8 bit RLE tile (header: y, x, width, height)
// A palette turns each source byte into palette[byte]; without a palette the
// decoders copy the bytes as-is. The ofst argument corresponds to the EDX
// register the original ASM callers fill with the tile fire/animation flag;
// draw_tile never reads it, so it is kept only for call compatibility.
// The original also required the global const1_1 to be non zero to take the
// palette translation paths; every live caller that passes a palette runs with
// const1_1 set, so the port keys on the palette pointer alone.
// bedlam.asm calls this through the draw_tile_ wrapper that converts the
// original Watcom register arguments to this cdecl signature; the ASM body was
// ported here and removed from bedlam.asm.
extern "C" void draw_tile(int32_t img_num, int32_t ofst, uint8_t *palette, uint8_t *screen_pos, const uint8_t *bin_ptr);