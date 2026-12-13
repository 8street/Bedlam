#include <algorithm>
#include <cstring>
#include <vector>

#include "bedlam_draw.h"
#include "test_framework.h"
#include "test_util.h"

namespace
{
    constexpr int k_buffer_width = 640;
    constexpr int k_buffer_height = 480;

    // The decoders draw into a fixed 640 byte wide buffer regardless of
    // GAME_SCREEN_WIDTH (that variable sizes the wider GAME_SCREEN_PTR buffer),
    // so every test gets one of its own.
    class Screen_buffer
    {
    public:
        Screen_buffer()
            : m_buffer(static_cast<size_t>(k_buffer_width) * k_buffer_height, 0)
        {
        }

        uint8_t *data()
        {
            return m_buffer.data();
        }

        uint8_t at(int x, int y) const
        {
            return m_buffer[static_cast<size_t>(k_buffer_width) * y + x];
        }

        void fill(uint8_t value)
        {
            std::fill(m_buffer.begin(), m_buffer.end(), value);
        }

    private:
        std::vector<uint8_t> m_buffer;
    };
} // namespace

TEST(draw_img_in_buffer_copies_a_raw_opaque_image)
{
    test_util::BIN_image image;
    image.flags = 0;
    image.width = 2;
    image.height = 2;
    image.data = { 1, 2, 3, 4 };

    const std::vector<uint8_t> bin = test_util::build_bin({ image });
    Screen_buffer screen;

    draw_IMG_in_buffer(0, 0, 20, 10, screen.data(), bin.data());

    CHECK_EQ(1, screen.at(10, 20));
    CHECK_EQ(2, screen.at(11, 20));
    CHECK_EQ(3, screen.at(10, 21));
    CHECK_EQ(4, screen.at(11, 21));
    // Neighbours stay untouched.
    CHECK_EQ(0, screen.at(9, 20));
    CHECK_EQ(0, screen.at(12, 21));
}

TEST(draw_img_in_buffer_uses_a_640_byte_row_stride)
{
    test_util::BIN_image image;
    image.flags = 0;
    image.width = 1;
    image.height = 3;
    image.data = { 7, 8, 9 };

    const std::vector<uint8_t> bin = test_util::build_bin({ image });
    Screen_buffer screen;

    // The engine sets GAME_SCREEN_WIDTH to the width of its own game screen
    // buffer (960 at the original resolution); the decoders must ignore it and
    // keep the hardcoded 0x280 stride of the original.
    const int32_t previous_stride = GAME_SCREEN_WIDTH;
    GAME_SCREEN_WIDTH = 960;
    draw_IMG_in_buffer(0, 0, 0, 0, screen.data(), bin.data());
    GAME_SCREEN_WIDTH = previous_stride;

    CHECK_EQ(7, screen.at(0, 0));
    CHECK_EQ(8, screen.at(0, 1));
    CHECK_EQ(9, screen.at(0, 2));
    CHECK_EQ(0, screen.at(1, 1));
}

TEST(draw_img_in_buffer_leaves_zero_pixels_untouched_when_transparent)
{
    test_util::BIN_image image;
    image.flags = 0;
    image.width = 2;
    image.height = 1;
    image.data = { 0xAA, 0x00 };

    const std::vector<uint8_t> bin = test_util::build_bin({ image });
    Screen_buffer screen;
    screen.fill(0x55); // pre-filled destination proves the pixels are skipped

    draw_IMG_in_buffer(0, 1, 5, 5, screen.data(), bin.data());

    CHECK_EQ(0xAA, screen.at(5, 5));
    CHECK_EQ(0x55, screen.at(6, 5));
}

TEST(draw_img_in_buffer_overwrites_zero_pixels_when_opaque)
{
    test_util::BIN_image image;
    image.flags = 0;
    image.width = 2;
    image.height = 1;
    image.data = { 0xAA, 0x00 };

    const std::vector<uint8_t> bin = test_util::build_bin({ image });
    Screen_buffer screen;
    screen.fill(0x55);

    draw_IMG_in_buffer(0, 0, 5, 5, screen.data(), bin.data());

    CHECK_EQ(0xAA, screen.at(5, 5));
    CHECK_EQ(0x00, screen.at(6, 5));
}

TEST(draw_img_in_buffer_applies_the_image_offset_flags)
{
    // The offset words are added zero-extended (the original uses movzx), so
    // they behave as unsigned deltas; keep the result inside the screen buffer.
    test_util::BIN_image image;
    image.flags = 0b10; // has offsets
    image.y_offset = 5;
    image.x_offset = 3;
    image.width = 1;
    image.height = 1;
    image.data = { 0x77 };

    const std::vector<uint8_t> bin = test_util::build_bin({ image });
    Screen_buffer screen;

    draw_IMG_in_buffer(0, 0, 100, 100, screen.data(), bin.data());

    CHECK_EQ(0x77, screen.at(103, 105));
    CHECK_EQ(0, screen.at(100, 100));
}

TEST(draw_img_in_buffer_selects_the_image_by_index)
{
    test_util::BIN_image first;
    first.flags = 0;
    first.width = 1;
    first.height = 1;
    first.data = { 0x11 };

    test_util::BIN_image second;
    second.flags = 0;
    second.width = 1;
    second.height = 1;
    second.data = { 0x22 };

    const std::vector<uint8_t> bin = test_util::build_bin({ first, second });
    Screen_buffer screen;

    draw_IMG_in_buffer(1, 0, 0, 0, screen.data(), bin.data());
    CHECK_EQ(0x22, screen.at(0, 0));

    draw_IMG_in_buffer(0, 0, 1, 0, screen.data(), bin.data());
    CHECK_EQ(0x11, screen.at(0, 1));
}

TEST(draw_img_in_buffer_decodes_a_rle_image_with_copy_and_skip_runs)
{
    // Command layout: bits 0-11 - length, bit 14 - end of row, bit 15 - skip a
    // run of pixels. In transparent mode the skip run leaves the destination
    // untouched, so a pre-filled buffer proves the pixels were skipped.
    test_util::BIN_image image;
    image.flags = 0b01; // RLE encoded
    image.width = 4;
    image.height = 1;
    // 0x0002 copies the two literal bytes, 0x8002 skips two pixels and ends the
    // row (bit 14).
    image.data = { 0x02, 0x00, 0xAA, 0xBB, 0x02, 0x80 };

    const std::vector<uint8_t> bin = test_util::build_bin({ image });
    Screen_buffer screen;
    screen.fill(0x55);

    draw_IMG_in_buffer(0, 1, 0, 0, screen.data(), bin.data());

    CHECK_EQ(0xAA, screen.at(0, 0));
    CHECK_EQ(0xBB, screen.at(1, 0));
    CHECK_EQ(0x55, screen.at(2, 0));
    CHECK_EQ(0x55, screen.at(3, 0));
}

TEST(draw_img_in_buffer_rle_literal_runs_are_copied_verbatim)
{
    // Original quirk: unlike the raw decoder, the RLE literal runs carry no
    // per-pixel transparency check, zero bytes inside a run are written as is.
    test_util::BIN_image image;
    image.flags = 0b01;
    image.width = 4;
    image.height = 1;
    // 0x0004 copies four literal bytes (including zeros), 0x4000 ends the row.
    image.data = { 0x04, 0x00, 0xAA, 0x00, 0xBB, 0x00, 0x00, 0x40 };

    const std::vector<uint8_t> bin = test_util::build_bin({ image });
    Screen_buffer screen;
    screen.fill(0x55);

    draw_IMG_in_buffer(0, 1, 0, 0, screen.data(), bin.data());

    CHECK_EQ(0xAA, screen.at(0, 0));
    CHECK_EQ(0x00, screen.at(1, 0));
    CHECK_EQ(0xBB, screen.at(2, 0));
    CHECK_EQ(0x00, screen.at(3, 0));
}

TEST(draw_img_in_buffer_rle_opaque_writes_zero_runs_as_zeros)
{
    // With transparent == 0 the bit 15 commands become runs of written zeros
    // instead of skipped pixels.
    test_util::BIN_image image;
    image.flags = 0b01;
    image.width = 4;
    image.height = 1;
    // 0x0002 copies two literal bytes, 0x8002 writes two zeros and ends the row.
    image.data = { 0x02, 0x00, 0xAA, 0xBB, 0x02, 0x80 };

    const std::vector<uint8_t> bin = test_util::build_bin({ image });
    Screen_buffer screen;
    screen.fill(0x55);

    draw_IMG_in_buffer(0, 0, 0, 0, screen.data(), bin.data());

    CHECK_EQ(0xAA, screen.at(0, 0));
    CHECK_EQ(0xBB, screen.at(1, 0));
    CHECK_EQ(0x00, screen.at(2, 0));
    CHECK_EQ(0x00, screen.at(3, 0));
}

TEST(draw_img_in_buffer_decodes_rle_rows_independently)
{
    test_util::BIN_image image;
    image.flags = 0b01;
    image.width = 2;
    image.height = 2;
    // Row 0 copies two pixels, row 1 skips two pixels.
    image.data = { 0x02, 0x40, 0x11, 0x22, 0x02, 0xC0 };

    const std::vector<uint8_t> bin = test_util::build_bin({ image });
    Screen_buffer screen;
    screen.fill(0x55);

    draw_IMG_in_buffer(0, 1, 0, 0, screen.data(), bin.data());

    CHECK_EQ(0x11, screen.at(0, 0));
    CHECK_EQ(0x22, screen.at(1, 0));
    CHECK_EQ(0x55, screen.at(0, 1));
    CHECK_EQ(0x55, screen.at(1, 1));
}

TEST(draw_img_in_buffer_handles_an_odd_rle_run_length)
{
    test_util::BIN_image image;
    image.flags = 0b01;
    image.width = 3;
    image.height = 1;
    // The transparent decoder copies whole words and then one extra byte for an
    // odd run length, so 0x4003 (three pixels, end of row) must produce 01 02 03.
    image.data = { 0x03, 0x40, 0x01, 0x02, 0x03 };

    const std::vector<uint8_t> bin = test_util::build_bin({ image });
    Screen_buffer screen;
    screen.fill(0x55);

    draw_IMG_in_buffer(0, 1, 0, 0, screen.data(), bin.data());

    CHECK_EQ(0x01, screen.at(0, 0));
    CHECK_EQ(0x02, screen.at(1, 0));
    CHECK_EQ(0x03, screen.at(2, 0));
    CHECK_EQ(0x55, screen.at(3, 0));
}

TEST(draw_img_in_buffer_draws_nothing_for_an_empty_image)
{
    test_util::BIN_image zero_width;
    zero_width.flags = 0;
    zero_width.width = 0;
    zero_width.height = 4;
    zero_width.data = { 1, 2, 3, 4 };

    test_util::BIN_image zero_height;
    zero_height.flags = 0;
    zero_height.width = 4;
    zero_height.height = 0;
    zero_height.data = { 1, 2, 3, 4 };

    const std::vector<uint8_t> bin = test_util::build_bin({ zero_width, zero_height });
    Screen_buffer screen;
    screen.fill(0x55);

    draw_IMG_in_buffer(0, 0, 0, 0, screen.data(), bin.data());
    draw_IMG_in_buffer(1, 0, 1, 0, screen.data(), bin.data());

    CHECK_EQ(0x55, screen.at(0, 0));
    CHECK_EQ(0x55, screen.at(1, 0));
}

TEST(draw_tile_copies_a_raw_64x64_tile_and_skips_zero_pixels)
{
    // A tile whose first header word is below 4 is stored as 64x64 raw bytes
    // right after the six byte image header; zero pixels leave the destination
    // untouched and every row starts 640 bytes apart.
    test_util::BIN_image image;
    image.flags = 0; // below 4 selects the raw branch of draw_tile
    image.width = 64;
    image.height = 64;
    image.data.assign(64 * 64, 0);

    image.data[0 * 64 + 0] = 0x11;
    image.data[0 * 64 + 63] = 0x22;
    image.data[63 * 64 + 0] = 0x33;
    image.data[63 * 64 + 63] = 0x44;

    const std::vector<uint8_t> bin = test_util::build_bin({ image });
    Screen_buffer screen;
    screen.fill(0x55);
    const uint8_t palette[256] = { 0 };

    draw_tile(0, 0, const_cast<uint8_t *>(palette), screen.data(), bin.data());

    CHECK_EQ(0x11, screen.at(0, 0));
    CHECK_EQ(0x22, screen.at(63, 0));
    CHECK_EQ(0x33, screen.at(0, 63));
    CHECK_EQ(0x44, screen.at(63, 63));
    CHECK_EQ(0x55, screen.at(1, 0));
    CHECK_EQ(0x55, screen.at(0, 1));
}

TEST(draw_tile_uses_a_640_byte_row_stride)
{
    // Like draw_IMG_in_buffer, draw_tile keeps the hardcoded 0x280 stride of the
    // original. GAME_SCREEN_WIDTH describes the engine's wider game screen
    // buffer (960 at 640x480) and must not leak into the decoders.
    test_util::BIN_image image;
    image.flags = 0; // plain 64x64 tile
    image.width = 64;
    image.height = 64;
    image.data.assign(64 * 64, 0);
    image.data[0 * 64 + 0] = 0x11;
    image.data[1 * 64 + 63] = 0x22;

    const std::vector<uint8_t> bin = test_util::build_bin({ image });
    Screen_buffer screen;

    const int32_t previous_stride = GAME_SCREEN_WIDTH;
    GAME_SCREEN_WIDTH = 960;
    draw_tile(0, 0, nullptr, screen.data(), bin.data());
    GAME_SCREEN_WIDTH = previous_stride;

    CHECK_EQ(0x11, screen.at(0, 0));
    CHECK_EQ(0x22, screen.at(63, 1));
    CHECK_EQ(0, screen.at(0, 1));
}

TEST(draw_tile_honours_the_drawn_position)
{
    test_util::BIN_image image;
    image.flags = 0;
    image.width = 64;
    image.height = 64;
    image.data.assign(64 * 64, 0);
    image.data[0] = 0x99;

    const std::vector<uint8_t> bin = test_util::build_bin({ image });
    Screen_buffer screen;
    screen.fill(0x55);
    const uint8_t palette[256] = { 0 };

    // (10, 20) inside the 640 wide buffer.
    draw_tile(0, 0, const_cast<uint8_t *>(palette), &screen.data()[20 * 640 + 10], bin.data());

    CHECK_EQ(0x99, screen.at(10, 20));
    CHECK_EQ(0x55, screen.at(11, 20));
}

TEST(draw_tile_rle_uses_the_position_words_and_the_row_counter)
{
    // An RLE tile header differs from the image header draw_IMG_in_buffer
    // reads: word 0 is the payload size (>= 4 selects the 8 bit RLE branch),
    // words 2 and 4 are the y and x position, word 6 is a zero gate and word
    // 8 is the row counter the decoders loop over; the payload starts at
    // offset 10. Most real GAMEGFX tiles have word 6 different from word 8,
    // so pin which word drives the loop: gate 1 with 3 rows must draw exactly
    // 3 rows at (x, y).
    test_util::BIN_image image;
    image.flags = 4;  // size word: 8 bit RLE branch, no offset words
    image.width = 2;  // word 2: y position
    image.height = 3; // word 4: x position

    test_util::append_u16(image.data, 1); // word 6: zero gate, non zero
    test_util::append_u16(image.data, 3); // word 8: three rows

    // Each row is one literal pixel: command 0x40 ends the row and its length
    // bits select a single byte, which the palette turns into 0xEE.
    const std::vector<uint8_t> payload = { 0x40, 0x11, 0x40, 0x11, 0x40, 0x11 };
    image.data.insert(image.data.end(), payload.begin(), payload.end());

    const std::vector<uint8_t> bin = test_util::build_bin({ image });
    Screen_buffer screen;
    screen.fill(0x55);

    uint8_t palette[256] = { 0 };
    palette[0x11] = 0xEE;

    draw_tile(0, 0, palette, screen.data(), bin.data());

    CHECK_EQ(0xEE, screen.at(3, 2));
    CHECK_EQ(0xEE, screen.at(3, 3));
    CHECK_EQ(0xEE, screen.at(3, 4));
    // The neighbours stay untouched: the tile is exactly one pixel wide and
    // the loop stopped after the word 8 rows.
    CHECK_EQ(0x55, screen.at(4, 2));
    CHECK_EQ(0x55, screen.at(3, 5));
}

TEST(draw_tile_rle_with_a_zero_gate_or_row_word_draws_nothing)
{
    // Both the gate word and the row counter return without drawing when
    // zero, even though the other one is non zero (original jz checks).
    test_util::BIN_image zero_gate;
    zero_gate.flags = 4;
    test_util::append_u16(zero_gate.data, 0); // word 6 gate: zero
    test_util::append_u16(zero_gate.data, 3); // word 8: three rows

    test_util::BIN_image zero_rows;
    zero_rows.flags = 4;
    test_util::append_u16(zero_rows.data, 1); // word 6 gate: non zero
    test_util::append_u16(zero_rows.data, 0); // word 8: zero rows

    const std::vector<uint8_t> payload = { 0x40, 0x11, 0x40, 0x11, 0x40, 0x11 };
    zero_gate.data.insert(zero_gate.data.end(), payload.begin(), payload.end());
    zero_rows.data.insert(zero_rows.data.end(), payload.begin(), payload.end());

    const std::vector<uint8_t> bin = test_util::build_bin({ zero_gate, zero_rows });
    Screen_buffer screen;
    screen.fill(0x55);

    uint8_t palette[256] = { 0 };
    palette[0x11] = 0xEE;

    draw_tile(0, 0, palette, screen.data(), bin.data());
    draw_tile(1, 0, palette, screen.data(), bin.data());

    CHECK_EQ(0x55, screen.at(0, 0));
    CHECK_EQ(0x55, screen.at(0, 1));
    CHECK_EQ(0x55, screen.at(0, 2));
}