#include "bedlam_draw.h"
#include "bedlam.h"
#include "bin_file.h"
#include "helper.h"
#include "helper_draw.h"
#include "sdl_event.h"
#include "sdl_timer.h"
#include "sdl_window.h"

uint8_t *SIDEBAR_BUFFER_PTR = nullptr;
uint8_t *MAP_BUFFER_PTR = nullptr;
uint8_t *SCREEN_BUFFER_PTR = nullptr;
uint8_t *GAME_SCREEN_PTR = nullptr;
volatile int32_t GAME_SCREEN_WIDTH;
volatile int32_t GAME_SCREEN_SIZE;
volatile int32_t LIMIT_GAME_SCREEN_WIDTH;
volatile int32_t LIMIT_GAME_SCREEN_HEIGHT;

volatile uint32_t SCREEN_SURFACE_WIDTH;
volatile uint32_t SCREEN_SURFACE_HEIGHT;

int32_t VETRICAL_TILE_LEVEL_OFFSET;
int32_t NUM_TILES_X;
int32_t NUM_TILES_Y;
int32_t NOT_VISIBLE_TILES_X;
int32_t NOT_VISIBLE_TILES_Y;
int32_t TILES_START_POS_X;
int32_t TILES_START_POS_Y;
uint32_t *Z_BUFFER_PTR;

int32_t DISPLACE_SCREEN_X;
int32_t DISPLACE_SCREEN_Y;

int32_t DISPLACE_ROBOT_ORIGIN_Y;

int32_t SIDEBAR_START_POS_X;

void clear_screen()
{
    GAME_WINDOW.clear_screen();
}

void copy_buffer_to_screen_and_unlock(uint8_t *buffer)
{
    GAME_WINDOW.fill_screen_surface(buffer);
    GAME_WINDOW.unlock_screen_surface();
}

void redraw()
{
    GAME_WINDOW.redraw();
}

int unlock_surface_and_wait(int time_to_waiting)
{
    GAME_WINDOW.unlock_screen_surface();
    WAITING_TIMER = 0;
    while (time_to_waiting > WAITING_TIMER)
    {
        SDL_events();
    }
    return 0;
}

void redraw_copy_buff_to_screen_and_unlock(uint8_t *screen_buf)
{
    GAME_WINDOW.redraw();
    GAME_WINDOW.fill_screen_surface(screen_buf);
}

// Copy map or game screen in screen surface
void draw_map_and_game_screen()
{
    GAME_WINDOW.draw_game_to_screen_buffer(GAME_SCREEN_PTR, dead_screen_scale);
}

void copy_screen_to_buffer(uint8_t *buffer_ptr)
{
    GAME_WINDOW.copy_screen_to_buffer(buffer_ptr);
}

void get_screen_buffer_ptr()
{
    GAME_WINDOW.lock_and_get_surface_ptr();
    // SCREEN_BUFFER_PTR already map with SCREEN_SURFACE->pixels
}

void correct_screen_pos()
{
    screen_x_pos += DISPLACE_SCREEN_X;
    screen_y_pos += DISPLACE_SCREEN_Y;
}

void unlock_screen_surface()
{
    GAME_WINDOW.unlock_screen_surface();
}

namespace
{
    // Image header flags of the BIN format (read at 00401E44).
    constexpr uint16_t IMAGE_FLAG_RLE = 0x0001;     // payload is RLE16 encoded
    constexpr uint16_t IMAGE_FLAG_OFFSETS = 0x0002; // two position delta words follow

    // draw_tile size words: 4 and above select the 8 bit RLE payload
    // (00401480), 1..3 the 16 bit RLE payload and 0 the plain 64x64 tile.
    constexpr uint16_t TILE_SIZE_8BIT_RLE = 4;
} // namespace

// 00401E39 draw_IMG_in_buffer
// Decodes image image_number from a BIN file into a fixed 640 byte wide buffer
// at (y_pos, x_pos); rows are 640 bytes apart (the 0x280 stride of the ASM
// original). When the header flag bit 1 is set, the image is drawn at
// y_pos + delta_y / x_pos + delta_x instead.
void draw_IMG_in_buffer(
    int32_t image_number, int16_t transparent, int32_t y_pos, int32_t x_pos, uint8_t *buffer, const uint8_t *bin_ptr)
{
    const uint8_t *src = BIN_File::get_img_header_ptr(bin_ptr, image_number);

    const uint16_t header_flags = read_word_with_shift(src);
    if (header_flags & IMAGE_FLAG_OFFSETS)
    {
        // The two delta words are added zero-extended (original movzx).
        y_pos += read_word_with_shift(src);
        x_pos += read_word_with_shift(src);
    }

    const int width = read_word_with_shift(src);
    const int height = read_word_with_shift(src);
    if (width == 0 || height == 0)
        return;

    uint8_t *dst = &buffer[ORIGINAL_GAME_WIDTH * y_pos + x_pos];
    const bool transparent_pixels = transparent != 0;

    if (header_flags & IMAGE_FLAG_RLE)
    {
        if (transparent_pixels)
            draw_image_rle16_transparent(src, dst, height);
        else
            draw_image_rle16_opaque(src, dst, height);
    }
    else
        draw_image_raw(src, dst, width, height, transparent_pixels);
}

// 00401471 draw_tile
// Decodes image img_num from a BIN file onto the screen at screen_pos; rows
// are 640 bytes apart.
void draw_tile(int32_t img_num, int32_t ofst, uint8_t *palette, uint8_t *screen_pos, const uint8_t *bin_ptr)
{
    const uint8_t *src = BIN_File::get_img_header_ptr(bin_ptr, img_num);

    const uint16_t size = read_word_with_shift(src);
    if (size == 0)
    {
        draw_tile_plain(src, screen_pos);
        return;
    }

    // Every RLE tile carries its own position and extent. The width word only
    // gates the image (a zero width draws nothing); the decoders loop over the
    // height word, which is the row counter of the original (ebx loaded at
    // 00401532 / 00401607, decremented once per row).
    const int y = read_word_with_shift(src);
    const int x = read_word_with_shift(src);
    const int width = read_word_with_shift(src);
    const int height = read_word_with_shift(src);
    if (width == 0 || height == 0)
        return;

    uint8_t *dst = &screen_pos[ORIGINAL_GAME_WIDTH * y + x];

    if (size >= TILE_SIZE_8BIT_RLE)
    {
        if (palette != nullptr)
            draw_tile_rle8(src, dst, height, palette);
        else
            draw_tile_rle8_no_palette(src, dst, height);
    }
    else
    {
        if (palette != nullptr)
            draw_tile_rle16(src, dst, height, palette);
        else
            draw_tile_rle16_no_palette(src, dst, height);
    }
}