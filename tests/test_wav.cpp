#include <cstring>
#include <string>
#include <vector>

#include "file.h"
#include "test_framework.h"
#include "test_util.h"
#include "wav.h"

namespace
{
    // The WAV container is written to disk verbatim, so the tests check the byte
    // layout the engine produces instead of only the accessors.
    uint16_t read_u16(const uint8_t *data, size_t offset)
    {
        uint16_t value = 0;
        std::memcpy(&value, data + offset, sizeof(value));
        return value;
    }

    uint32_t read_u32(const uint8_t *data, size_t offset)
    {
        uint32_t value = 0;
        std::memcpy(&value, data + offset, sizeof(value));
        return value;
    }

    bool has_magic(const uint8_t *data, size_t offset, const char *magic)
    {
        return std::memcmp(data + offset, magic, 4) == 0;
    }

    std::vector<uint8_t> make_samples(size_t count)
    {
        std::vector<uint8_t> samples(count);
        for (size_t i = 0; i < count; ++i)
        {
            samples[i] = static_cast<uint8_t>(i);
        }
        return samples;
    }
} // namespace

TEST(wav_header_has_the_expected_riff_layout)
{
    CHECK_EQ(44u, sizeof(WAV_header));
    CHECK_EQ(16u, PCM_SIZE);
}

TEST(wav_load_from_mem_builds_a_riff_wave_container)
{
    const std::vector<uint8_t> samples = make_samples(16);
    WAV wav;
    CHECK_EQ(0, wav.load_from_mem(samples.data(), samples.size()));

    CHECK_EQ(sizeof(WAV_header) + samples.size(), wav.get_size());
    const uint8_t *const data = wav.get_data();
    CHECK(has_magic(data, 0, "RIFF"));
    CHECK(has_magic(data, 8, "WAVE"));
    CHECK(has_magic(data, 12, "fmt "));
    CHECK(has_magic(data, 36, "data"));

    // Chunk sizes follow the RIFF rule: 36 bytes of header plus the payload.
    CHECK_EQ(36u + samples.size(), read_u32(data, 4));
    CHECK_EQ(samples.size(), read_u32(data, 40));
    CHECK_EQ(16u, read_u32(data, 16)); // fmt chunk size
    CHECK_EQ(1u, read_u16(data, 20));  // PCM
}

TEST(wav_load_from_mem_uses_the_default_sound_card_format)
{
    const std::vector<uint8_t> samples = make_samples(8);
    WAV wav;
    wav.load_from_mem(samples.data(), samples.size());

    CHECK_EQ(11025, wav.get_samplerate());
    CHECK_EQ(1, wav.get_num_channels());
    CHECK_EQ(8, wav.get_bits_per_sample());

    const uint8_t *const data = wav.get_data();
    CHECK_EQ(11025u, read_u32(data, 24));
    CHECK_EQ(1u, read_u16(data, 22));
    CHECK_EQ(8u, read_u16(data, 34));
    // bytesPerSec = rate * channels * bits / 8, blockAlign = channels * bits / 8
    CHECK_EQ(11025u, read_u32(data, 28));
    CHECK_EQ(1u, read_u16(data, 32));
}

TEST(wav_load_from_mem_copies_the_payload_after_the_header)
{
    const std::vector<uint8_t> samples = make_samples(32);
    WAV wav;
    wav.load_from_mem(samples.data(), samples.size());

    const std::vector<uint8_t> payload(wav.get_data() + sizeof(WAV_header), wav.get_data() + wav.get_size());
    CHECK_EQ(samples, payload);
}

TEST(wav_load_from_mem_accepts_the_extreme_valid_parameters)
{
    const std::vector<uint8_t> samples = make_samples(4);
    WAV wav;
    CHECK_EQ(0, wav.load_from_mem(samples.data(), samples.size(), 384000, 32, 8));
    CHECK_EQ(384000, wav.get_samplerate());
    CHECK_EQ(32, wav.get_bits_per_sample());
    CHECK_EQ(8, wav.get_num_channels());

    const uint8_t *const data = wav.get_data();
    CHECK_EQ(384000u * 8u * 32u / 8u, read_u32(data, 28));
    CHECK_EQ(8u * 32u / 8u, read_u16(data, 32));
}

TEST(wav_load_from_mem_rejects_out_of_range_parameters)
{
    const std::vector<uint8_t> samples = make_samples(4);

    WAV samplerate_wav;
    CHECK_EQ(-1, samplerate_wav.load_from_mem(samples.data(), samples.size(), 384001, 8, 1));

    WAV bits_wav;
    CHECK_EQ(-1, bits_wav.load_from_mem(samples.data(), samples.size(), 11025, 33, 1));

    WAV channels_wav;
    CHECK_EQ(-1, channels_wav.load_from_mem(samples.data(), samples.size(), 11025, 8, 9));
}

TEST(wav_load_from_mem_rejects_empty_input)
{
    WAV null_wav;
    CHECK_EQ(-1, null_wav.load_from_mem(nullptr, 16));

    const std::vector<uint8_t> samples = make_samples(4);
    WAV zero_wav;
    CHECK_EQ(-1, zero_wav.load_from_mem(samples.data(), 0));
    CHECK_EQ(0u, zero_wav.get_size());
}

TEST(wav_copy_constructor_duplicates_the_buffer)
{
    const std::vector<uint8_t> samples = make_samples(12);
    const WAV source(samples.data(), samples.size());

    const WAV copy(source);
    CHECK_EQ(source.get_size(), copy.get_size());
    CHECK_NE(source.get_data(), copy.get_data());
    CHECK_EQ(0, std::memcmp(source.get_data(), copy.get_data(), source.get_size()));
}

TEST(wav_load_from_path_reads_raw_files_as_default_pcm)
{
    const test_util::Test_dir dir;
    const std::vector<uint8_t> samples = make_samples(10);
    test_util::write_file(dir.path() / "sound.raw", samples);

    const WAV wav((dir.path() / "sound.raw").string());
    // Raw PCM gets a default 11025 Hz / 8 bit / mono header prepended.
    CHECK_EQ(sizeof(WAV_header) + samples.size(), wav.get_size());
    CHECK_EQ(11025, wav.get_samplerate());
    CHECK_EQ(1, wav.get_num_channels());
    CHECK_EQ(0, std::memcmp(wav.get_data() + sizeof(WAV_header), samples.data(), samples.size()));
}

TEST(wav_load_from_path_keeps_wave_files_untouched)
{
    const test_util::Test_dir dir;
    std::vector<uint8_t> samples = make_samples(20);
    // A "wave" file on disk already contains a header, the engine stores it as is.
    samples.insert(samples.begin(), 6, 0x55);
    test_util::write_file(dir.path() / "music.wav", samples);

    const WAV wav((dir.path() / "music.wav").string());
    CHECK_EQ(samples.size(), wav.get_size());
    CHECK_EQ(0, std::memcmp(wav.get_data(), samples.data(), samples.size()));
}

TEST(wav_load_from_path_is_case_insensitive_about_the_extension)
{
    const test_util::Test_dir dir;
    const std::vector<uint8_t> samples = make_samples(4);
    test_util::write_file(dir.path() / "SOUND.RAW", samples);

    const WAV wav((dir.path() / "SOUND.RAW").string());
    CHECK_EQ(sizeof(WAV_header) + samples.size(), wav.get_size());
}

TEST(wav_load_from_path_reports_unknown_formats)
{
    const test_util::Test_dir dir;
    const std::vector<uint8_t> samples = make_samples(4);
    test_util::write_file(dir.path() / "voice.txt", samples);

    const WAV wav((dir.path() / "voice.txt").string());
    CHECK_EQ(0u, wav.get_size());
}

TEST(wav_can_be_built_from_an_open_file_object)
{
    const test_util::Test_dir dir;
    const std::vector<uint8_t> samples = make_samples(16);
    test_util::write_file(dir.path() / "effect.raw", samples);

    const File file((dir.path() / "effect.raw").string());
    const WAV wav(file);

    CHECK_EQ(sizeof(WAV_header) + samples.size(), wav.get_size());
    CHECK_EQ(0, std::memcmp(wav.get_data() + sizeof(WAV_header), samples.data(), samples.size()));
}

TEST(wav_constructor_from_path_and_from_memory_agree)
{
    const test_util::Test_dir dir;
    const std::vector<uint8_t> samples = make_samples(24);
    test_util::write_file(dir.path() / "same.raw", samples);

    const WAV from_path((dir.path() / "same.raw").string());
    const WAV from_memory(samples.data(), samples.size());

    CHECK_EQ(from_path.get_size(), from_memory.get_size());
    CHECK_EQ(0, std::memcmp(from_path.get_data(), from_memory.get_data(), from_path.get_size()));
}