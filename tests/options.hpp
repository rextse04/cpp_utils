#pragma once
#include <optional>
#include <boost/program_options.hpp>

namespace utils::test {
    namespace po = boost::program_options;

    template <typename T>
    struct test_options_param {
        const char* name, desc;
        std::optional<T> default_value;
    };
    inline class test_options_t {
        
    } test_options;
}