#include <algorithm>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "helper.h"

// 00402965 Bedlam 1
void clear_buffer(uint32_t size, uint8_t *buffer)
{
    memset(buffer, 0, size);
}

// not present
bool bittest(int32_t value, int32_t bit)
{
    return value & (1 << bit);
}

// not present
uint8_t BYTE2(uint32_t value)
{
    uint32_t ret = (value & 0x00FF0000) >> 16;
    return static_cast<uint8_t>(ret);
}

// not present
void fill_buffer_with_zeros(uint8_t *&dst, size_t length)
{
    if (length == 0)
    {
        return;
    }
    memset(dst, 0, length);
    dst += length;

    // Original do/while fill of a zero length run: one byte is written and the
    // counter wraps, so the loop never ends (00401F6F). Kept for fidelity.
    // uint32_t remaining = 0;
    // do
    //{
    //    *dst++ = 0;
    //} while (--remaining != 0);
}

// 0041EBF8 Bedlam 1
// Hack equival SQRT(X^2 + Y^2)
int get_distance(int delta_x, int delta_y)
{
    int x1 = abs(delta_x);
    int y1 = abs(delta_y);
    if (x1 <= y1)
    {
        x1 >>= 1;
    }
    else
    {
        y1 >>= 1;
    }
    return x1 + y1;
}

// 000305D4 Bedlam 2
long get_file_size(FILE *fp)
{
    long curr_pos = ftell(fp);
    fseek(fp, 0L, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, curr_pos, SEEK_SET);
    return sz;
}

std::string to_lower(const std::string &str)
{
    std::string ret_str(str);
    std::transform(ret_str.begin(), ret_str.end(), ret_str.begin(), ::tolower);
    return ret_str;
}

std::string to_upper(const std::string &str)
{
    std::string ret_str(str);
    std::transform(ret_str.begin(), ret_str.end(), ret_str.begin(), ::toupper);
    return ret_str;
}

bool str_are_equal(const char *str1, const char *str2)
{
#ifdef _MSC_VER
    return !_stricmp(str1, str2);
#else
    return !strcasecmp(str1, str2);
#endif
}