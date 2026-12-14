#include "helper_draw.h"

// The BIN image decoders live in this header as inline functions so the
// draw_* entry points of bedlam_draw.cpp can inline them; fill_buffer_with_zeros
// and read_word_with_shift come from helper.cpp / helper.h.
