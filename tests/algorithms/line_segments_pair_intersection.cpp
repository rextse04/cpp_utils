#define BOOST_TEST_MODULE algorithms/line_segments_pair_intersection.hpp
#include <common.hpp>
#include <array>
#include <algorithms/line_segments_pair_intersection.hpp>

using namespace utils;
static constexpr ordered_field_op_functors funcs{.epsilon = []() -> double { return 1e-9; }};

BOOST_AUTO_TEST_CASE(sanity_test) {
    constexpr std::array<double, 3> P0{0, 0, 0}, P1{1, 1, 0}, Q0{0, 1, 0}, Q1{1, 0, 0};
    std::array<double, 3> out;
    const auto result = line_segments_pair_intersection(P0, P1, Q0, Q1, out.begin(), {}, funcs);
    BOOST_REQUIRE(result);
    BOOST_CHECK_EQUAL(out[0], 0.5);
    BOOST_CHECK_EQUAL(out[1], 0.5);
    BOOST_CHECK_EQUAL(out[2], 0);
}