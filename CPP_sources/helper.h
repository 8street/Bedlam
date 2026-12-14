#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>

void clear_buffer(uint32_t size, uint8_t *buffer);
bool bittest(int32_t value, int32_t bit);
uint8_t BYTE2(uint32_t value);
int get_distance(int delta_x, int delta_y);
long get_file_size(FILE *fp);
std::string to_lower(const std::string &str);
std::string to_upper(const std::string &str);

// Reads the 16 bit little-endian word at ptr and advances ptr by two bytes.
// The BIN image headers and the RLE command streams are sequences of such
// words; the RLE decoders call it for every command, so it stays inline.
inline uint16_t read_word_with_shift(const uint8_t *&ptr)
{
    uint16_t value;
    memcpy(&value, ptr, sizeof(value));
    ptr += 2;
    return value;
}

// The literal-run and zero-fill runs of the original decoders are do/while
// loops ("dec ecx; jnz"), so a zero length run still writes one byte and then
// wraps the 32 bit counter. fill_buffer_with_zeros keeps that behaviour for
// the degenerate zero length case (which hangs on the original) and fills the
// destination with memset otherwise.
void fill_buffer_with_zeros(uint8_t *&dst, size_t length);

template<class T> T set_bit(T number, uint32_t bit)
{
    return number | 1UL << bit;
}

template<class T> T reset_bit(T number, uint32_t bit)
{
    return number & ~(1UL << bit);
}

template<class T> bool check_bit(T number, uint32_t bit)
{
    return (number >> bit) & 1U;
}

bool str_are_equal(const char *str1, const char *str2);