// Link support for the test binary.
//
// bedlam_draw.cpp is the permanent home of draw_IMG_in_buffer / draw_tile and
// of the drawing entry points called from bedlam.asm. Besides the pure
// decoders it also references symbols that live outside the tested C++ code:
// the globals owned by the assembly (public in bedlam.inc) and the SDL
// event/timer/window layer. The test binary has no MASM object and never
// opens a window, so this file provides link-only definitions for them.
//
// None of the functions below is ever called by the tests; they only need to
// resolve. The definitions must match the declarations in the headers, so a
// signature change here fails the build instead of drifting silently.

#include "bedlam.h"
#include "bedlam_draw.h"
#include "screen_data.h"
#include "sdl_event.h"
#include "sdl_texture.h"
#include "sdl_timer.h"
#include "sdl_window.h"
#include "tiles.h"

// Globals owned by bedlam.asm.
volatile int32_t screen_x_pos;
volatile int32_t screen_y_pos;
volatile int32_t dead_screen_scale;

// Owned by the SDL timer layer (sdl_timer.cpp); the tests never run the
// event loop.
volatile int32_t WAITING_TIMER;

// Owned by the SDL event layer (sdl_event.cpp); unlock_surface_and_wait and
// the palette animation poll events, which the tests never do.
int SDL_events()
{
    return 0;
}

// The Window object and the methods bedlam_draw.cpp references. The real
// implementations live in sdl_window.cpp, which needs the whole SDL layer;
// GAME_WINDOW is never initialized or used by the tests.
Window GAME_WINDOW;

Window::Window()
{
}

Window::~Window()
{
}

int Window::clear_screen()
{
    return 0;
}

int Window::fill_screen_surface(uint8_t *buffer_ptr)
{
    return 0;
}

int Window::unlock_screen_surface() const
{
    return 0;
}

int Window::redraw()
{
    return 0;
}

int Window::copy_screen_to_buffer(uint8_t *buffer_ptr)
{
    return 0;
}

uint8_t *Window::lock_and_get_surface_ptr()
{
    return nullptr;
}

int Window::draw_game_to_screen_buffer(uint8_t *game_screen_ptr, int32_t dead_screen_scale)
{
    return 0;
}

// Default constructors/destructors of the Window members, needed to build and
// destroy the GAME_WINDOW object above.
Screen_data::Screen_data()
{
}

Screen_data::~Screen_data()
{
}

Texture::Texture()
{
}

Texture::~Texture()
{
}

Tiles::Tiles()
{
}

Tiles::~Tiles()
{
}