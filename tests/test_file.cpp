#include <cstring>
#include <string>
#include <vector>

#include "file.h"
#include "test_framework.h"
#include "test_util.h"

namespace
{
    const std::vector<uint8_t> k_payload = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08 };
} // namespace

TEST(file_exist_reports_missing_and_present_files)
{
    const test_util::Test_dir dir;
    const std::string path = (dir.path() / "missing.bin").string();

    CHECK_FALSE(File::exist(path));

    test_util::write_file(dir.path() / "present.bin", k_payload);
    CHECK(File::exist((dir.path() / "present.bin").string()));
}

TEST(file_constructor_from_path_loads_the_file_contents)
{
    const test_util::Test_dir dir;
    test_util::write_file(dir.path() / "data.bin", k_payload);

    const File file((dir.path() / "data.bin").string());

    CHECK_EQ(k_payload.size(), file.get_size());
    CHECK_EQ(0, std::memcmp(file.get_ptr(), k_payload.data(), k_payload.size()));
    CHECK_EQ(0x0201u, file.get_file_header()); // first two bytes, little endian
}

TEST(file_constructor_from_data_writes_the_file)
{
    const test_util::Test_dir dir;
    const std::string path = (dir.path() / "written.bin").string();

    const File file(path, k_payload);

    CHECK_EQ(k_payload.size(), file.get_size());
    CHECK_EQ(k_payload, test_util::read_file(dir.path() / "written.bin"));
}

TEST(file_save_creates_parent_directories_and_returns_zero)
{
    const test_util::Test_dir dir;
    const std::string path = (dir.path() / "nested" / "deeper" / "saved.bin").string();

    File file;
    CHECK_EQ(0, file.save(path, k_payload));

    CHECK_EQ(k_payload, test_util::read_file(dir.path() / "nested" / "deeper" / "saved.bin"));
    CHECK_EQ(k_payload.size(), file.get_size());
}

TEST(file_save_overwrites_previous_contents)
{
    const test_util::Test_dir dir;
    const std::string path = (dir.path() / "overwrite.bin").string();

    File file(path, k_payload);
    const std::vector<uint8_t> replacement = { 0xAA, 0xBB };
    CHECK_EQ(0, file.save(path, replacement));

    CHECK_EQ(replacement, test_util::read_file(dir.path() / "overwrite.bin"));
    // save() replaces the in-memory buffer too, so the header now comes from
    // the replacement data (0xAA, 0xBB little endian).
    CHECK_EQ(0xBBAAu, file.get_file_header());
}

TEST(file_load_returns_zero_for_the_current_path_without_rereading)
{
    const test_util::Test_dir dir;
    test_util::write_file(dir.path() / "loaded.bin", k_payload);

    File file;
    CHECK_EQ(0, file.load((dir.path() / "loaded.bin").string()));
    CHECK_EQ(k_payload.size(), file.get_size());

    // Loading the same path again is a no-op and still succeeds.
    CHECK_EQ(0, file.load((dir.path() / "loaded.bin").string()));
    CHECK_EQ(k_payload.size(), file.get_size());
}

TEST(file_load_reads_a_different_path_from_disk)
{
    const test_util::Test_dir dir;
    test_util::write_file(dir.path() / "first.bin", k_payload);
    const std::vector<uint8_t> second_payload = { 0x11, 0x22, 0x33 };
    test_util::write_file(dir.path() / "second.bin", second_payload);

    File file;
    CHECK_EQ(0, file.load((dir.path() / "first.bin").string()));
    CHECK_EQ(0, file.load((dir.path() / "second.bin").string()));

    CHECK_EQ(second_payload.size(), file.get_size());
    CHECK_EQ(0, std::memcmp(file.get_ptr(), second_payload.data(), second_payload.size()));
}

TEST(file_path_accessors_split_the_path)
{
    const test_util::Test_dir dir;
    const std::string path = (dir.path() / "folder" / "archive.bin").string();

    File file(path, k_payload);

    CHECK_EQ(path, file.get_full_path());
    CHECK_EQ((dir.path() / "folder").string(), file.get_directory());
    CHECK_EQ("archive.bin", file.get_filename());
    CHECK_EQ(".bin", file.get_extension());
}

TEST(file_default_constructor_starts_empty)
{
    File file;

    CHECK_EQ(0u, file.get_size());
    CHECK_EQ(std::string(""), file.get_full_path());
    CHECK_EQ(std::string(""), file.get_filename());
    CHECK_EQ(std::string(""), file.get_extension());
}