#include <string>
#include <vector>

#include "save.h"
#include "test_framework.h"
#include "test_util.h"

namespace
{
    constexpr size_t k_saves_size = 900;    // SAVES_FILE_SIZE from save.cpp
    constexpr size_t k_hiscores_size = 120; // HISCORES_FILE_SIZE from save.cpp

    std::vector<uint8_t> pattern(size_t size, uint8_t seed)
    {
        std::vector<uint8_t> data(size);
        for (size_t i = 0; i < size; ++i)
        {
            data[i] = static_cast<uint8_t>(seed + i);
        }
        return data;
    }
} // namespace

TEST(saves_do_not_exist_in_an_empty_directory)
{
    const test_util::Test_dir dir;

    CHECK_EQ(0, saves_exist());
    CHECK_EQ(0, hiscores_exist());
}

TEST(saves_to_disk_creates_the_saves_directory_and_file)
{
    const test_util::Test_dir dir;
    // The save API writes through a non-const buffer, so keep the vector mutable.
    std::vector<uint8_t> save_data = pattern(k_saves_size, 0x10);

    CHECK_EQ(0, saves_to_disk(save_data.data()));

    CHECK_EQ(1, saves_exist());
    CHECK_EQ(0, hiscores_exist());
    CHECK_EQ(save_data, test_util::read_file(dir.path() / "SAVES" / "SAVED.BDL"));
}

TEST(get_saves_reads_back_what_saves_to_disk_wrote)
{
    const test_util::Test_dir dir;
    std::vector<uint8_t> save_data = pattern(k_saves_size, 0x20);
    CHECK_EQ(0, saves_to_disk(save_data.data()));

    std::vector<uint8_t> loaded(k_saves_size, 0xFF);
    CHECK_EQ(0, get_saves(loaded.data()));
    CHECK_EQ(save_data, loaded);
}

TEST(get_saves_reports_a_missing_file)
{
    const test_util::Test_dir dir;

    std::vector<uint8_t> loaded(k_saves_size, 0xFF);
    CHECK_EQ(-1, get_saves(loaded.data()));
}

TEST(get_saves_reports_a_corrupted_file_size)
{
    const test_util::Test_dir dir;
    // A file with the right name but the wrong size must be rejected, not read.
    test_util::write_file(dir.path() / "SAVES" / "SAVED.BDL", pattern(100, 0x30));

    std::vector<uint8_t> loaded(k_saves_size, 0xFF);
    CHECK_EQ(-1, get_saves(loaded.data()));
}

TEST(hiscores_round_trip)
{
    const test_util::Test_dir dir;
    std::vector<uint8_t> hiscores = pattern(k_hiscores_size, 0x40);

    CHECK_EQ(0, hiscores_to_disk(hiscores.data()));
    CHECK_EQ(1, hiscores_exist());
    CHECK_EQ(hiscores, test_util::read_file(dir.path() / "SAVES" / "HISCORE.BDL"));

    std::vector<uint8_t> loaded(k_hiscores_size, 0xFF);
    CHECK_EQ(0, get_hiscores(loaded.data()));
    CHECK_EQ(hiscores, loaded);
}

TEST(get_hiscores_reports_a_missing_file)
{
    const test_util::Test_dir dir;

    std::vector<uint8_t> loaded(k_hiscores_size, 0xFF);
    CHECK_EQ(-1, get_hiscores(loaded.data()));
}

TEST(copy_data_from_file_uses_the_requested_size)
{
    const test_util::Test_dir dir;
    const std::vector<uint8_t> data = pattern(16, 0x50);
    test_util::write_file(dir.path() / "custom.bin", data);

    std::vector<uint8_t> loaded(16, 0xFF);
    CHECK_EQ(0, copy_data_from_file((dir.path() / "custom.bin").string(), loaded.data(), 16));
    CHECK_EQ(data, loaded);

    // One byte too many must not be read from a 16 byte file.
    std::vector<uint8_t> oversized(17, 0xFF);
    CHECK_EQ(-1, copy_data_from_file((dir.path() / "custom.bin").string(), oversized.data(), 17));
}

TEST(save_data_to_file_writes_exactly_the_requested_bytes)
{
    const test_util::Test_dir dir;
    std::vector<uint8_t> data = pattern(7, 0x60);

    CHECK_EQ(0, save_data_to_file((dir.path() / "out.bin").string(), data.data(), data.size()));
    CHECK_EQ(data, test_util::read_file(dir.path() / "out.bin"));
}

TEST(saves_and_hiscores_are_independent_files)
{
    const test_util::Test_dir dir;

    CHECK_EQ(0, saves_to_disk(pattern(k_saves_size, 0x70).data()));
    CHECK_EQ(1, saves_exist());
    CHECK_EQ(0, hiscores_exist());

    CHECK_EQ(0, hiscores_to_disk(pattern(k_hiscores_size, 0x80).data()));
    CHECK_EQ(1, saves_exist());
    CHECK_EQ(1, hiscores_exist());

    std::vector<uint8_t> saves(k_saves_size, 0xFF);
    std::vector<uint8_t> hiscores(k_hiscores_size, 0xFF);
    CHECK_EQ(0, get_saves(saves.data()));
    CHECK_EQ(0, get_hiscores(hiscores.data()));
    CHECK_EQ(0x70, saves[0]);
    CHECK_EQ(0x80, hiscores[0]);
}