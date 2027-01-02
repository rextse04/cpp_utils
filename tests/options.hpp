#pragma once
#include <boost/program_options.hpp>
#include <optional>

namespace utils::test {
    namespace po = boost::program_options;

    template <typename T>
    struct test_options_param {
        const char* name, desc;
        std::optional<T> default_value;
    };
    inline class test_options_t {
    private:
        po::options_description desc_;
        po::variables_map vars_;
    public:
        template <typename T>
        void subscribe(const test_options_param<T>& param);
        template <typename T>
        T get(const char* name);
        template <typename T>
        T get(const test_options_param<T>& param);
    } test_options;
}