#include <algorithm>
#include <cstring>
#include <vector>

#include "exported_func.h"
#include "test_framework.h"
#include "test_util.h"

namespace
{
    constexpr int k_buffer_width = 640;
    constexpr int k_buffer_height = 480;

    // The engine draws into a fixed 640 byte wide screen buffer, every test needs
    // one of its own.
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

    draw_IMG_in_buffer(0, 0, 0, 0, screen.data(), bin.data());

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
    std::vector<uint8_t> screen(static_cast<size_t>(k_buffer_width) * k_buffer_height, 0x55);
    const uint8_t palette[256] = { 0 };

    draw_tile(0, 0, const_cast<uint8_t *>(palette), screen.data(), bin.data());

    CHECK_EQ(0x11, screen[0]);
    CHECK_EQ(0x22, screen[63]);
    CHECK_EQ(0x33, screen[63 * 640]);
    CHECK_EQ(0x44, screen[63 * 640 + 63]);
    CHECK_EQ(0x55, screen[1]);
    CHECK_EQ(0x55, screen[64]);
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
    std::vector<uint8_t> screen(static_cast<size_t>(k_buffer_width) * k_buffer_height, 0x55);
    const uint8_t palette[256] = { 0 };

    // (10, 20) inside the 640 wide buffer.
    draw_tile(0, 0, const_cast<uint8_t *>(palette), &screen[20 * 640 + 10], bin.data());

    CHECK_EQ(0x99, screen[20 * 640 + 10]);
    CHECK_EQ(0x55, screen[20 * 640 + 11]);
}