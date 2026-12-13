#pragma once
// Minimal test harness. No external framework, no CTest, no dynamic discovery:
// tests are plain functions registered at static initialization time and run by
// tests/main.cpp. A non-zero exit code is all CI needs.
#include <cstdint>
#include <cstdio>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace test_framework
{
    struct Test_case
    {
        const char *name;
        void (*fn)();
    };

    inline std::vector<Test_case> &registry()
    {
        static std::vector<Test_case> cases;
        return cases;
    }

    inline int &failure_count()
    {
        static int failures = 0;
        return failures;
    }

    inline std::string &current_test()
    {
        static std::string name;
        return name;
    }

    struct Test_registrar
    {
        Test_registrar(const char *name, void (*fn)())
        {
            registry().push_back(Test_case{ name, fn });
        }
    };

    // Renders a value for a failure message. The overloads below matter because
    // std::ostream prints uint8_t and char as characters, not numbers.
    template<typename T> std::string to_str(const T &value)
    {
        std::ostringstream stream;
        stream << value;
        return stream.str();
    }

    inline std::string to_str(bool value)
    {
        return value ? "true" : "false";
    }

    inline std::string to_str(uint8_t value)
    {
        return std::to_string(static_cast<unsigned>(value));
    }

    inline std::string to_str(int8_t value)
    {
        return std::to_string(static_cast<int>(value));
    }

    // Vectors are compared element wise in tests, so print the size and a prefix of
    // the content instead of leaving the message without any detail.
    template<typename T> std::string to_str(const std::vector<T> &values)
    {
        std::ostringstream stream;
        stream << "vector(" << values.size() << ")[";
        const size_t printed = values.size() < 8 ? values.size() : 8;
        for (size_t i = 0; i < printed; ++i)
        {
            if (i != 0)
            {
                stream << " ";
            }
            if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>)
            {
                stream << std::hex << static_cast<unsigned long long>(values[i]);
            }
            else
            {
                stream << values[i];
            }
        }
        if (printed != values.size())
        {
            stream << " ...";
        }
        stream << "]";
        return stream.str();
    }

    inline void report_failure(const char *file, int line, const std::string &message)
    {
        ++failure_count();
        std::printf("FAIL %s:%d in %s\n     %s\n", file, line, current_test().c_str(), message.c_str());
    }

} // namespace test_framework

#define TEST(name)                                                                                                             \
    static void name();                                                                                                        \
    static const ::test_framework::Test_registrar test_registrar_##name(#name, name);                                          \
    static void name()

#define CHECK(condition)                                                                                                       \
    do                                                                                                                         \
    {                                                                                                                          \
        if (!(condition))                                                                                                      \
        {                                                                                                                      \
            ::test_framework::report_failure(__FILE__, __LINE__, "CHECK(" #condition ") is false");                            \
        }                                                                                                                      \
    } while (false)

#define CHECK_FALSE(condition)                                                                                                 \
    do                                                                                                                         \
    {                                                                                                                          \
        if ((condition))                                                                                                       \
        {                                                                                                                      \
            ::test_framework::report_failure(__FILE__, __LINE__, "CHECK_FALSE(" #condition ") is true");                       \
        }                                                                                                                      \
    } while (false)

#define CHECK_EQ(expected, actual)                                                                                             \
    do                                                                                                                         \
    {                                                                                                                          \
        auto &&expected_value = (expected);                                                                                    \
        auto &&actual_value = (actual);                                                                                        \
        if (!(expected_value == actual_value))                                                                                 \
        {                                                                                                                      \
            ::test_framework::report_failure(                                                                                  \
                __FILE__, __LINE__,                                                                                            \
                "CHECK_EQ(" #expected ", " #actual "): expected " + ::test_framework::to_str(expected_value) + ", got "        \
                    + ::test_framework::to_str(actual_value));                                                                 \
        }                                                                                                                      \
    } while (false)

#define CHECK_NE(actual, unexpected)                                                                                           \
    do                                                                                                                         \
    {                                                                                                                          \
        auto &&actual_value = (actual);                                                                                        \
        auto &&unexpected_value = (unexpected);                                                                                \
        if ((actual_value == unexpected_value))                                                                                \
        {                                                                                                                      \
            ::test_framework::report_failure(                                                                                  \
                __FILE__, __LINE__,                                                                                            \
                "CHECK_NE(" #actual ", " #unexpected "): both are " + ::test_framework::to_str(actual_value));                 \
        }                                                                                                                      \
    } while (false)