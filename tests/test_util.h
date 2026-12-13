#pragma once
// Helpers shared by the tests: a private directory per test and builders for the
// synthetic .BIN image format used by BIN_File and draw_IMG_in_buffer.
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace test_util
{
    /// Switches the working directory to a fresh subdirectory of the test process
    /// directory and removes it on destruction. Needed by tests that exercise code
    /// resolving relative paths (save.cpp, options, File).
    class Test_dir
    {
    public:
        Test_dir()
        {
            static unsigned counter = 0;
            const unsigned index = counter++;
            m_saved_path = std::filesystem::current_path();
            m_path = m_saved_path / ("test_dir_" + std::to_string(index));
            std::filesystem::create_directories(m_path);
            std::filesystem::current_path(m_path);
        }

        ~Test_dir()
        {
            std::error_code error;
            std::filesystem::current_path(m_saved_path);
            std::filesystem::remove_all(m_path, error);
        }

        Test_dir(const Test_dir &) = delete;
        Test_dir &operator=(const Test_dir &) = delete;

        const std::filesystem::path &path() const
        {
            return m_path;
        }

    private:
        std::filesystem::path m_path;
        std::filesystem::path m_saved_path;
    };

    /// Writes a byte vector to disk without going through the File class, so that a
    /// File bug cannot hide a save/bin_file bug.
    inline void write_file(const std::filesystem::path &path, const std::vector<uint8_t> &data)
    {
        std::filesystem::create_directories(path.parent_path());
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        file.write(reinterpret_cast<const char *>(data.data()), static_cast<std::streamsize>(data.size()));
    }

    inline std::vector<uint8_t> read_file(const std::filesystem::path &path)
    {
        std::ifstream file(path, std::ios::binary);
        return std::vector<uint8_t>((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    }

    inline void append_u16(std::vector<uint8_t> &data, uint16_t value)
    {
        data.insert(data.end(), reinterpret_cast<const uint8_t *>(&value), reinterpret_cast<const uint8_t *>(&value) + 2);
    }

    inline void append_u32(std::vector<uint8_t> &data, uint32_t value)
    {
        data.insert(data.end(), reinterpret_cast<const uint8_t *>(&value), reinterpret_cast<const uint8_t *>(&value) + 4);
    }

    /// Image description used to build a synthetic .BIN file. The layout matches the
    /// original format: a 16 bit image count, a table of 32 bit offsets and then the
    /// image headers with their pixel data.
    struct BIN_image
    {
        uint16_t flags = 0; // bit 0 - RLE encoded, bit 1 - has offsets
        uint16_t width = 0;
        uint16_t height = 0;
        int16_t y_offset = 0;
        int16_t x_offset = 0;
        std::vector<uint8_t> data; // already encoded pixel data
    };

    /// Builds the byte image of a .BIN file. The offset stored in a table entry is
    /// measured from that very entry, which is how both BIN_File and
    /// draw_IMG_in_buffer read it.
    inline std::vector<uint8_t> build_bin(const std::vector<BIN_image> &images)
    {
        const uint32_t header_size = 2;
        std::vector<uint8_t> data;
        append_u16(data, static_cast<uint16_t>(images.size()));

        const uint32_t table_size = static_cast<uint32_t>(images.size()) * 4;
        const uint32_t table_begin = header_size;

        // Reserve space for the offset table, then place every image right after it.
        for (uint32_t i = 0; i < table_size; i += 4)
        {
            append_u32(data, 0);
        }

        std::vector<uint32_t> offsets;
        for (const BIN_image &image : images)
        {
            const uint32_t image_begin = static_cast<uint32_t>(data.size());
            append_u16(data, image.flags);
            if (image.flags & 0b10)
            {
                append_u16(data, static_cast<uint16_t>(image.y_offset));
                append_u16(data, static_cast<uint16_t>(image.x_offset));
            }
            append_u16(data, image.width);
            append_u16(data, image.height);
            data.insert(data.end(), image.data.begin(), image.data.end());
            offsets.push_back(image_begin);
        }

        for (uint32_t i = 0; i < offsets.size(); ++i)
        {
            const uint32_t entry = table_begin + i * 4;
            const uint32_t relative = offsets[i] - entry;
            std::memcpy(&data[entry], &relative, sizeof(relative));
        }

        return data;
    }

} // namespace test_util