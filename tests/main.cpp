// Test runner. Runs every registered test in a private temporary directory and
// reports failures on stdout. The exit code is non-zero when at least one
// assertion failed, which is what the CI jobs check.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

#include "test_framework.h"

namespace
{
    /// Switches the process working directory to a fresh temporary folder and
    /// removes it when the scope ends. Needed because production code (File,
    /// save.cpp) resolves paths relative to the current directory, and because
    /// globals with side effects are constructed before main() runs.
    class Working_dir
    {
    public:
        Working_dir()
        {
            m_saved_path = std::filesystem::current_path();
            const long long stamp = std::chrono::steady_clock::now().time_since_epoch().count();
            m_path = std::filesystem::temp_directory_path() / ("bedlam_tests_" + std::to_string(stamp));
            std::filesystem::create_directories(m_path);
            std::filesystem::current_path(m_path);
        }

        ~Working_dir()
        {
            std::error_code error;
            std::filesystem::current_path(m_saved_path);
            std::filesystem::remove_all(m_path, error);
        }

        Working_dir(const Working_dir &) = delete;
        Working_dir &operator=(const Working_dir &) = delete;

    private:
        std::filesystem::path m_path;
        std::filesystem::path m_saved_path;
    };

    bool by_name(const test_framework::Test_case &left, const test_framework::Test_case &right)
    {
        return std::strcmp(left.name, right.name) < 0;
    }
} // namespace

int main()
{
    Working_dir working_dir;

    // Registration order across translation units is unspecified, so sort by
    // name to keep the output reproducible.
    std::vector<test_framework::Test_case> cases = test_framework::registry();
    std::sort(cases.begin(), cases.end(), by_name);

    std::printf(
        "Running %d test cases in %s\n\n", static_cast<int>(cases.size()), std::filesystem::current_path().string().c_str());

    int failed_cases = 0;
    for (const test_framework::Test_case &test_case : cases)
    {
        test_framework::current_test() = test_case.name;
        const int failures_before = test_framework::failure_count();
        test_case.fn();
        const int failures_after = test_framework::failure_count();
        const bool passed = failures_before == failures_after;
        failed_cases += passed ? 0 : 1;
        std::printf("[%s] %s\n", passed ? " OK " : "FAIL", test_case.name);
        std::fflush(stdout);
    }

    const int failures = test_framework::failure_count();
    std::printf(
        "\n%d test cases, %d passed, %d failed, %d failed assertion(s)\n", static_cast<int>(cases.size()),
        static_cast<int>(cases.size()) - failed_cases, failed_cases, failures);
    std::fflush(stdout);

    return failures == 0 ? 0 : 1;
}