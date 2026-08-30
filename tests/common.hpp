#pragma once
#define BOOST_TEST_DYN_LINK
#define BOOST_TEST_MAIN
#include <boost/test/unit_test.hpp>
#include <boost/test/data/test_case.hpp>
#include <type_traits>
#include <vector>
#include <boost/stacktrace.hpp>

#define CONCAT2(x, y) x ## y
#define CONCAT(x, y) CONCAT2(x, y)
#define BOOST_ANON_TEST_CASE(...) BOOST_AUTO_TEST_CASE(CONCAT(test_, __LINE__) __VA_OPT__(,) __VA_ARGS__)

#define BOOST_CHECK_EQUAL_TYPES(...) BOOST_CHECK((std::is_same_v<__VA_ARGS__>))

#define BOOST_CALL_TEST_PROC(proc, ...) BOOST_TEST_CONTEXT(__FILE__ << "(" << __LINE__ << ")") { proc(__VA_ARGS__); }

class lifetime_tracker {
public:
    inline static std::vector<boost::stacktrace::stacktrace>
        default_construction, copy_construction, move_construction, copy_assignment, move_assignment, destruction;
    static void log(std::vector<boost::stacktrace::stacktrace>& log) { log.emplace_back(); }
    static void clear() {
        default_construction.clear();
        copy_construction.clear();
        move_construction.clear();
        copy_assignment.clear();
        move_assignment.clear();
        destruction.clear();
    }

    lifetime_tracker() { log(default_construction); }
    lifetime_tracker(const lifetime_tracker&) { log(copy_construction); }
    lifetime_tracker(lifetime_tracker&&) { log(move_construction); }
    lifetime_tracker& operator=(const lifetime_tracker&) { log(copy_assignment); return *this; }
    lifetime_tracker& operator=(lifetime_tracker&&) { log(move_assignment); return *this; }
    ~lifetime_tracker() { log(destruction); }
};