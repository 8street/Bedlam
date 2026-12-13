#include <string>
#include <vector>

#include "bin_file.h"
#include "test_framework.h"
#include "test_util.h"

namespace
{
    // Builds a .BIN file with one raw image and one offset-carrying image and
    // returns its path on disk.
    std::string write_sample_bin(const test_util::Test_dir &dir)
    {
        test_util::BIN_image raw;
        raw.flags = 0;
        raw.width = 12;
        raw.height = 34;
        raw.data = { 0xDE, 0xAD, 0xBE, 0xEF };

        test_util::BIN_image offset_image;
        offset_image.flags = 0b10; // has offsets
        offset_image.y_offset = 7;
        offset_image.x_offset = 3;
        offset_image.width = 5;
        offset_image.height = 6;
        offset_image.data = { 0x11, 0x22, 0x33 };

        const std::vector<uint8_t> bin = test_util::build_bin({ raw, offset_image });
        const std::string path = (dir.path() / "sample.bin").string();
        test_util::write_file(dir.path() / "sample.bin", bin);
        return path;
    }
} // namespace

TEST(bin_file_reports_the_image_count)
{
    const test_util::Test_dir dir;
    const std::string path = write_sample_bin(dir);

    const BIN_File bin_file(path);
    CHECK_EQ(2, bin_file.get_img_count());
}

TEST(bin_file_reports_an_empty_image_count)
{
    const test_util::Test_dir dir;
    const std::vector<uint8_t> bin = test_util::build_bin({});
    const std::string path = (dir.path() / "empty.bin").string();
    test_util::write_file(dir.path() / "empty.bin", bin);

    const BIN_File bin_file(path);
    CHECK_EQ(0, bin_file.get_img_count());
}

TEST(bin_file_reads_dimensions_of_an_image_without_offsets)
{
    const test_util::Test_dir dir;
    const std::string path = write_sample_bin(dir);

    const BIN_File bin_file(path);
    CHECK_EQ(12, bin_file.get_img_width(0));
    CHECK_EQ(34, bin_file.get_img_height(0));
    // Without the offset flag both offsets read as zero.
    CHECK_EQ(0, bin_file.get_img_x_offset(0));
    CHECK_EQ(0, bin_file.get_img_y_offset(0));
}

TEST(bin_file_reads_dimensions_of_an_image_with_offsets)
{
    const test_util::Test_dir dir;
    const std::string path = write_sample_bin(dir);

    const BIN_File bin_file(path);
    CHECK_EQ(5, bin_file.get_img_width(1));
    CHECK_EQ(6, bin_file.get_img_height(1));
    CHECK_EQ(3, bin_file.get_img_x_offset(1));
    CHECK_EQ(7, bin_file.get_img_y_offset(1));
}

TEST(bin_file_resolves_every_image_index_to_its_own_header)
{
    const test_util::Test_dir dir;
    const std::string path = write_sample_bin(dir);

    BIN_File bin_file(path);

    const uint8_t *const first_header = bin_file.get_img_header_ptr(0);
    const uint8_t *const second_header = bin_file.get_img_header_ptr(1);
    CHECK_NE(first_header, second_header);

    // The header starts with the image flags word.
    CHECK_EQ(0x00u, first_header[0]);
    CHECK_EQ(0x00u, first_header[1]);
    CHECK_EQ(0x02u, second_header[0]); // bit 1 - has offsets
    CHECK_EQ(0x00u, second_header[1]);
}

TEST(bin_file_data_pointer_skips_the_header_with_offsets)
{
    const test_util::Test_dir dir;
    const std::string path = write_sample_bin(dir);

    BIN_File bin_file(path);

    // For offset carrying images the data starts ten bytes after the header.
    const uint8_t *const data = bin_file.get_img_data_ptr(1);
    CHECK_EQ(0x11, data[0]);
    CHECK_EQ(0x22, data[1]);
    CHECK_EQ(0x33, data[2]);

    const uint8_t *const mutable_data = bin_file.get_img_data_ptr(1);
    CHECK_EQ(data, mutable_data);
}

TEST(bin_file_header_pointers_agree_between_const_and_non_const)
{
    const test_util::Test_dir dir;
    const std::string path = write_sample_bin(dir);

    BIN_File bin_file(path);
    const BIN_File &const_bin_file = bin_file;

    CHECK_EQ(bin_file.get_img_header_ptr(0), const_bin_file.get_img_header_ptr(0));
    CHECK_EQ(bin_file.get_img_data_ptr(1), const_bin_file.get_img_data_ptr(1));
    CHECK_EQ(bin_file.get_img_count(), const_bin_file.get_img_count());
    CHECK_EQ(bin_file.get_img_width(1), const_bin_file.get_img_width(1));
}