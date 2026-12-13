#include <algorithm>
#include <vector>

#include "resolutions.h"
#include "test_framework.h"

TEST(resolution_equality_requires_both_dimensions)
{
    CHECK(Resolution(640, 480) == Resolution(640, 480));
    CHECK_FALSE(Resolution(640, 480) == Resolution(800, 600));
    CHECK_FALSE(Resolution(640, 480) == Resolution(641, 480));
    CHECK_FALSE(Resolution(640, 480) == Resolution(640, 481));
}

TEST(resolution_ordering_compares_the_screen_area_not_the_dimensions)
{
    // The original compares w * h, so 640x480 and 800x384 are "equal" for the
    // ordering operators even though neither dimension matches.
    const Resolution small_res(640, 480);     // 307200
    const Resolution same_area_res(800, 384); // 307200
    const Resolution big_res(800, 600);       // 480000

    CHECK(small_res <= same_area_res);
    CHECK(same_area_res <= small_res);
    CHECK_FALSE(small_res < same_area_res);
    CHECK_FALSE(same_area_res < small_res);

    CHECK(small_res < big_res);
    CHECK(big_res > small_res);
    CHECK(big_res >= small_res);
    CHECK_FALSE(big_res <= small_res);
    CHECK_FALSE(small_res > big_res);
}

TEST(resolution_copy_assignment_copies_both_fields)
{
    Resolution source(1024, 768);
    Resolution target(1, 1);
    target = source;

    CHECK_EQ(1024, target.get_width());
    CHECK_EQ(768, target.get_height());
}

TEST(resolution_default_constructor_starts_at_zero)
{
    const Resolution res;
    CHECK_EQ(0, res.get_width());
    CHECK_EQ(0, res.get_height());
}

TEST(resolution_arithmetic_helpers_keep_the_original_semantics)
{
    const Resolution source(3, 4);
    const Resolution negated = -source;
    CHECK_EQ(-3, negated.get_width());
    CHECK_EQ(-4, negated.get_height());

    const Resolution difference = source - Resolution(1, 2);
    CHECK_EQ(2, difference.get_width());
    CHECK_EQ(2, difference.get_height());

    const Resolution absolute = Resolution::abs(Resolution(-5, 6));
    CHECK_EQ(5, absolute.get_width());
    CHECK_EQ(6, absolute.get_height());

    // operator+ mutates the left operand and returns it by reference.
    Resolution sum(1, 2);
    sum + Resolution(3, 4);
    CHECK_EQ(4, sum.get_width());
    CHECK_EQ(6, sum.get_height());
}

TEST(resolution_settings_stores_every_constructor_field)
{
    const Resolution_settings settings(Resolution(640, 480), 36, 37, 9, 11, 304, -256, 16);

    CHECK_EQ(640, settings.m_resolution.get_width());
    CHECK_EQ(480, settings.m_resolution.get_height());
    CHECK_EQ(36, settings.m_num_tiles_x);
    CHECK_EQ(37, settings.m_num_tiles_y);
    CHECK_EQ(9, settings.m_not_visible_tiles_x);
    CHECK_EQ(11, settings.m_not_visible_tiles_y);
    CHECK_EQ(304, settings.m_tiles_start_pos_x);
    CHECK_EQ(-256, settings.m_tiles_start_pos_y);
    CHECK_EQ(16, settings.m_displace_origin_y);
}

TEST(resolution_settings_default_is_empty)
{
    const Resolution_settings settings;

    CHECK_EQ(0, settings.m_resolution.get_width());
    CHECK_EQ(0, settings.m_resolution.get_height());
    CHECK_EQ(0, settings.m_num_tiles_x);
    CHECK_EQ(0, settings.m_num_tiles_y);
    CHECK_EQ(0, settings.m_not_visible_tiles_x);
    CHECK_EQ(0, settings.m_not_visible_tiles_y);
    CHECK_EQ(0, settings.m_tiles_start_pos_x);
    CHECK_EQ(0, settings.m_tiles_start_pos_y);
    CHECK_EQ(0, settings.m_displace_origin_y);
    CHECK_EQ(0, settings.m_vertical_tile_offset);
}

TEST(resolution_settings_sorts_by_screen_area)
{
    std::vector<Resolution_settings> settings = {
        Resolution_settings(Resolution(1920, 1080), 90),
        Resolution_settings(Resolution(640, 480), 36),
        Resolution_settings(Resolution(800, 600), 46),
        Resolution_settings(Resolution(1024, 768), 56),
    };

    std::sort(settings.begin(), settings.end());

    CHECK_EQ(640, settings[0].m_resolution.get_width());
    CHECK_EQ(480, settings[0].m_resolution.get_height());
    CHECK_EQ(800, settings[1].m_resolution.get_width());
    CHECK_EQ(600, settings[1].m_resolution.get_height());
    CHECK_EQ(1024, settings[2].m_resolution.get_width());
    CHECK_EQ(768, settings[2].m_resolution.get_height());
    CHECK_EQ(1920, settings[3].m_resolution.get_width());
    CHECK_EQ(1080, settings[3].m_resolution.get_height());
}

TEST(resolution_settings_ordering_follows_the_area_rule)
{
    const Resolution_settings small_settings(Resolution(640, 480));
    const Resolution_settings big_settings(Resolution(800, 600));

    CHECK(small_settings < big_settings);
    CHECK_FALSE(big_settings < small_settings);
    CHECK_FALSE(small_settings < small_settings);
}