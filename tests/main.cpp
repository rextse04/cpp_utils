#include <options.hpp>
#include <boost/test/unit_test.hpp>
#include <exception>
#include <iostream>

bool init_unit_test();

int main(int argc, char* argv[]) {
    try {
        if (!utils::test::test_options.parse(argc, argv)) {
            std::cout << utils::test::test_options.description() << '\n';
            return 0;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return boost::unit_test::unit_test_main(
        &init_unit_test,
        utils::test::test_options.forwarded_argc(),
        utils::test::test_options.forwarded_argv());
}
