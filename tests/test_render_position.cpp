#include "render_position.h"
#include "test_framework.h"

TEST(render_position_stores_the_render_source_rect)
{
    Render_position position;
    CHECK_EQ(0, position.set_render_source(12, 34, 56, 78));

    const SDL_Rect *source = position.get_render_source();
    CHECK_EQ(12, source->x);
    CHECK_EQ(34, source->y);
    CHECK_EQ(56, source->w);
    CHECK_EQ(78, source->h);
}

TEST(render_position_stores_the_render_destination_rect)
{
    Render_position position;
    CHECK_EQ(0, position.set_render_destination(-4, 6, 8, 10));

    const SDL_Rect *destination = position.get_render_destination();
    CHECK_EQ(-4, destination->x);
    CHECK_EQ(6, destination->y);
    CHECK_EQ(8, destination->w);
    CHECK_EQ(10, destination->h);
}

TEST(render_position_starts_with_zeroed_rects)
{
    Render_position position;

    CHECK_EQ(0, position.get_render_source()->x);
    CHECK_EQ(0, position.get_render_source()->y);
    CHECK_EQ(0, position.get_render_source()->w);
    CHECK_EQ(0, position.get_render_source()->h);
    CHECK_EQ(0, position.get_render_destination()->x);
    CHECK_EQ(0, position.get_render_destination()->w);
}

TEST(render_position_source_and_destination_are_independent)
{
    Render_position position;
    position.set_render_source(1, 2, 3, 4);
    position.set_render_destination(5, 6, 7, 8);

    CHECK_EQ(1, position.get_render_source()->x);
    CHECK_EQ(5, position.get_render_destination()->x);

    position.set_render_source(9, 9, 9, 9);
    CHECK_EQ(9, position.get_render_source()->x);
    CHECK_EQ(5, position.get_render_destination()->x);
}