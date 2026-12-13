#pragma once
#include "file.h"

class BIN_File : public File
{
public:
    BIN_File();
    BIN_File(const std::string &path);

    // Resolves the offset table entry of image img in a raw BIN blob into the
    // start of its header. The 16 bit image count at the beginning of a BIN
    // file is followed by one 32 bit offset per image, stored relative to the
    // entry itself (00401E44). The static overload takes the blob pointer
    // directly so code that only borrows the pointer from ASM (the draw_*
    // entry points) shares the format logic without owning a File.
    static const uint8_t *get_img_header_ptr(const uint8_t *bin_ptr, int32_t img);

    int get_img_count() const;
    int get_img_height(int img) const;
    int get_img_width(int img) const;
    int get_img_x_offset(int img) const;
    int get_img_y_offset(int img) const;

    uint8_t *get_img_header_ptr(int img);
    uint8_t *get_img_data_ptr(int img);
    const uint8_t *get_img_header_ptr(int img) const;
    const uint8_t *get_img_data_ptr(int img) const;

private:
};
