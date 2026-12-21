#define BOOST_TEST_MODULE containers/order_statistic_tree.hpp
#include <common.hpp>
#include <containers/order_statistic_tree.hpp>
#include <string>
#include <array>
#include <string_view>

using namespace utils;

using OST = order_statistic_tree<std::string>;
#define VALUES_INIT {"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"}
static constexpr std::array<std::string_view, 10> values VALUES_INIT;

static void basic_test_empty_check(const OST& t, bool empty = true) {
    BOOST_CHECK_EQUAL(t.empty(), empty);
    BOOST_CHECK_EQUAL(t.size() == 0, empty);
    BOOST_CHECK_EQUAL(t.begin() == t.end(), empty);
    if (empty) BOOST_CHECK_THROW(t.at(0), std::out_of_range);
    BOOST_CHECK_EQUAL(t.lookup(0).has_value(), !empty);
}
static void basic_test_element_check(const OST& t, std::size_t i, std::string_view value) {
    BOOST_CHECK_EQUAL(t[i], value);
    BOOST_CHECK_EQUAL(t.at(i), value);
    BOOST_CHECK_EQUAL(*t.lookup(i), value);
    BOOST_CHECK_EQUAL(*t.find(i), value);
    BOOST_CHECK_EQUAL(*t.lower_bound(i), value);
}
static void basic_test_core(const OST& t) {
    BOOST_CALL_TEST_PROC(basic_test_empty_check, t, false);
    BOOST_CHECK_EQUAL(t.size(), values.size());
    for (std::size_t i = 0; i < values.size(); ++i) {
        BOOST_CALL_TEST_PROC(basic_test_element_check, t, i, values[i]);
        if (i+1 != values.size()) BOOST_CHECK_EQUAL(*t.upper_bound(i), values[i+1]);
        BOOST_CHECK_EQUAL_COLLECTIONS(t.equal_range(i).first, t.equal_range(i).second, values.begin() + i, values.begin() + i + 1);
    }
    BOOST_CHECK_EQUAL_COLLECTIONS(t.begin(), t.end(), values.begin(), values.end());
}
static void basic_test_clear(OST& t) {
    t.clear();
    BOOST_CALL_TEST_PROC(basic_test_empty_check, t);
}
BOOST_AUTO_TEST_CASE(basic_test) {
    {
        OST t(values.begin(), values.end());
        BOOST_CALL_TEST_PROC(basic_test_core, t);
    }
    {
        OST t VALUES_INIT;
        BOOST_CALL_TEST_PROC(basic_test_core, t);
    }
    {
        OST t(std::from_range, values);
        BOOST_CALL_TEST_PROC(basic_test_core, t);
    }
    OST t;
    BOOST_CALL_TEST_PROC(basic_test_empty_check, t)

    t.assign(values.begin(), values.end());
    BOOST_CALL_TEST_PROC(basic_test_core, t);

    t.assign_range(values);
    BOOST_CALL_TEST_PROC(basic_test_core, t);
    BOOST_CALL_TEST_PROC(basic_test_clear, t);

    for (std::string_view value : values) t.emplace_back(value);
    BOOST_CALL_TEST_PROC(basic_test_core, t);
    t.push_back("ten");
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 10, "ten");
    t.push_back("eleven");
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 10, "ten");
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 11, "eleven");
    t.pop_back();
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 10, "ten");
    t.pop_back();
    BOOST_CALL_TEST_PROC(basic_test_core, t);
    t.push_front("negative one");
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 0, "negative one");
    t.emplace_front("negative two");
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 0, "negative two");
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 1, "negative one");
    t.pop_front();
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 0, "negative one");
    t.pop_front();
    BOOST_CALL_TEST_PROC(basic_test_core, t);
    BOOST_CALL_TEST_PROC(basic_test_clear, t);
}