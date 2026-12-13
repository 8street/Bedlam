#include <string>
#include <vector>

#include "helper.h"
#include "test_framework.h"

TEST(clear_buffer_zeroes_only_the_requested_range)
{
    uint8_t buffer[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    clear_buffer(4, buffer);

    CHECK_EQ(0, buffer[0]);
    CHECK_EQ(0, buffer[1]);
    CHECK_EQ(0, buffer[2]);
    CHECK_EQ(0, buffer[3]);
    // Bytes behind the requested size must stay untouched.
    CHECK_EQ(5, buffer[4]);
    CHECK_EQ(8, buffer[7]);
}

TEST(clear_buffer_zeroes_a_whole_buffer)
{
    std::vector<uint8_t> buffer(64, 0xAB);
    clear_buffer(64, buffer.data());

    CHECK_EQ(0, buffer[0]);
    CHECK_EQ(0, buffer[63]);
}

TEST(bittest_reports_set_bits)
{
    CHECK(bittest(0x0008, 3));
    CHECK_FALSE(bittest(0x0008, 2));
    CHECK(bittest(0xFFFF, 15));
    CHECK_FALSE(bittest(0x0000, 0));
    CHECK(bittest(0x0001, 0));
}

TEST(byte2_extracts_bits_16_to_23_of_a_word)
{
    CHECK_EQ(0x34, BYTE2(0x12345678u));
    CHECK_EQ(0x00, BYTE2(0x00000000u));
    CHECK_EQ(0xFF, BYTE2(0xFFFFFFFFu));
    CHECK_EQ(0xAB, BYTE2(0x00AB0000u));
    CHECK_EQ(0x00, BYTE2(0x12000000u)); // the high byte is not byte 2
}

TEST(get_distance_matches_the_original_sqrt_hack)
{
    // The original halves the smaller delta and adds both, so this is neither
    // Euclidean nor Manhattan distance. Values below are the engine behaviour.
    CHECK_EQ(0, get_distance(0, 0));
    CHECK_EQ(5, get_distance(3, 4)); // 1 + 4
    CHECK_EQ(5, get_distance(-3, -4));
    CHECK_EQ(5, get_distance(4, 3)); // 4 + 1
    CHECK_EQ(10, get_distance(10, 0));
    CHECK_EQ(10, get_distance(7, 6)); // 7 + 3
}

TEST(get_distance_is_symmetric_for_signs)
{
    CHECK_EQ(get_distance(12, 5), get_distance(-12, 5));
    CHECK_EQ(get_distance(12, 5), get_distance(12, -5));
    CHECK_EQ(get_distance(12, 5), get_distance(-12, -5));
}

TEST(to_lower_and_to_upper_only_touch_letters)
{
    CHECK_EQ("abc", to_lower("ABC"));
    CHECK_EQ("ab1_", to_lower("AB1_"));
    CHECK_EQ("", to_lower(""));
    CHECK_EQ("ABC", to_upper("abc"));
    CHECK_EQ("A1_", to_upper("a1_"));
    CHECK_EQ(std::string("mixed"), to_lower("Mixed"));
}

TEST(str_are_equal_ignores_case)
{
    CHECK(str_are_equal("BEDLAM", "bedlam"));
    CHECK(str_are_equal("bedlam", "BedLaM"));
    CHECK(str_are_equal("", ""));
    CHECK_FALSE(str_are_equal("bedlam", "bedlam2"));
    CHECK_FALSE(str_are_equal("bed", "bedlam"));
}

TEST(bit_helpers_set_reset_and_check_single_bits)
{
    CHECK_EQ(0x08u, set_bit<uint32_t>(0x00u, 3));
    CHECK_EQ(0xFFFFFFFFu, set_bit<uint32_t>(0xFFFFFFFEu, 0));
    CHECK_EQ(0xF7u, reset_bit<uint32_t>(0xFFu, 3));
    CHECK_EQ(0xFFFFFFFEu, reset_bit<uint32_t>(0xFFFFFFFFu, 0));

    CHECK(check_bit<uint32_t>(0x08u, 3));
    CHECK_FALSE(check_bit<uint32_t>(0x08u, 2));
    CHECK_FALSE(check_bit<uint8_t>(0u, 0));
}