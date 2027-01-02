#define BOOST_TEST_MODULE algorithms/line_segments_pair_intersection.hpp
#include <common.hpp>
#include <array>
#include <cassert>
#include <initializer_list>
#include <algorithms/line_segments_pair_closest_points.hpp>

using namespace utils;

BOOST_AUTO_TEST_SUITE(basic_tests)
static constexpr ordered_field_op_functors funcs{.epsilon = []() -> double { return 1e-9; }};
static std::array<double, 3> P, Q;

static constexpr void check_closest(std::initializer_list<double> P, std::initializer_list<double> Q) {
    assert(P.size() == Q.size());
    BOOST_CHECK_EQUAL_COLLECTIONS(P.begin(), P.begin() + P.size(), P.begin(), P.end());
    BOOST_CHECK_EQUAL_COLLECTIONS(Q.begin(), Q.begin() + Q.size(), Q.begin(), Q.end());
}
static constexpr void check_intersection(std::initializer_list<double> X) {
    BOOST_CALL_TEST_PROC(check_closest, X, X);
}

BOOST_AUTO_TEST_CASE(sanity_test) {
    constexpr std::array<double, 3> P0{0, 0, 0}, P1{1, 1, 0}, Q0{0, 1, 0}, Q1{1, 0, 0};
    const auto result = line_segments_pair_closest_points(P0, P1, Q0, Q1, P.begin(), Q.begin(), {}, funcs);
    BOOST_CALL_TEST_PROC(check_intersection, {0.5, 0.5, 0});
    BOOST_CHECK_EQUAL(get<0>(result.outs), P.end());
    BOOST_CHECK_EQUAL(get<1>(result.outs), Q.end());
}
BOOST_AUTO_TEST_SUITE_END()