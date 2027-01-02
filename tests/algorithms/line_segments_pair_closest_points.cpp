#define BOOST_TEST_MODULE algorithms/line_segments_pair_closest_points.hpp
#include <common.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <inplace_vector>
#include <algorithms/line_segments_pair_closest_points.hpp>

using namespace utils;

static constexpr ordered_field_op_functors funcs{.epsilon = []() -> double { return 1e-9; }};
static constexpr double tol = 1e-8;

template <std::size_t N>
static std::array<double, N> point(std::initializer_list<double> values) {
    std::array<double, N> result{};
    std::copy(values.begin(), values.end(), result.begin());
    return result;
}

template <std::size_t N>
static double dist_sq(const std::array<double, N>& a, const std::array<double, N>& b) {
    double sum = 0;
    for (std::size_t i = 0; i < N; ++i) {
        const double delta = a[i] - b[i];
        sum += delta * delta;
    }
    return sum;
}

template <std::size_t N>
static void point_check(const std::array<double, N>& got, const std::array<double, N>& expected) {
    for (std::size_t i = 0; i < N; ++i) {
        BOOST_CHECK_SMALL(got[i] - expected[i], tol);
    }
}

template <std::size_t N>
static void on_segment_check(const std::array<double, N>& x, const std::array<double, N>& a, const std::array<double, N>& b) {
    const double length_sq = dist_sq(a, b);
    if (length_sq <= tol * tol) {
        BOOST_CALL_TEST_PROC(point_check, x, a);
        return;
    }
    double dot = 0;
    for (std::size_t i = 0; i < N; ++i) dot += (x[i] - a[i]) * (b[i] - a[i]);
    const double s = dot / length_sq;
    BOOST_CHECK_GE(s, -tol);
    BOOST_CHECK_LE(s, 1 + tol);
    std::array<double, N> projected{};
    for (std::size_t i = 0; i < N; ++i) projected[i] = a[i] + s * (b[i] - a[i]);
    BOOST_CALL_TEST_PROC(point_check, x, projected);
}

template <std::size_t N>
static double sampled_min_dist_sq(
    const std::array<double, N>& p0, const std::array<double, N>& p1,
    const std::array<double, N>& q0, const std::array<double, N>& q1) {
    double best = dist_sq(p0, q0);
    constexpr int samples = 200;
    for (int i = 0; i <= samples; ++i) {
        const double s = static_cast<double>(i) / samples;
        std::array<double, N> p{};
        for (std::size_t k = 0; k < N; ++k) p[k] = p0[k] + s * (p1[k] - p0[k]);
        for (int j = 0; j <= samples; ++j) {
            const double t = static_cast<double>(j) / samples;
            std::array<double, N> q{};
            for (std::size_t k = 0; k < N; ++k) q[k] = q0[k] + t * (q1[k] - q0[k]);
            best = std::min(best, dist_sq(p, q));
        }
    }
    return best;
}

template <std::size_t N, typename Funcs = ordered_field_op_functors<>>
static void closest_check(
    const std::array<double, N>& p0, const std::array<double, N>& p1,
    const std::array<double, N>& q0, const std::array<double, N>& q1,
    Funcs local_funcs = Funcs()) {
    std::array<double, N> p{}, q{};
    const auto result = line_segments_pair_closest_points(p0, p1, q0, q1, p.begin(), q.begin(), {}, local_funcs);
    BOOST_CHECK(get<0>(result.outs) == p.end());
    BOOST_CHECK(get<1>(result.outs) == q.end());
    BOOST_CALL_TEST_PROC(on_segment_check, p, p0, p1);
    BOOST_CALL_TEST_PROC(on_segment_check, q, q0, q1);
    const double got = dist_sq(p, q);
    const double sampled = sampled_min_dist_sq(p0, p1, q0, q1);
    BOOST_CHECK_LE(got, sampled + 1e-6);
}

template <std::size_t N>
static void closest_points_check(
    const std::array<double, N>& p0, const std::array<double, N>& p1,
    const std::array<double, N>& q0, const std::array<double, N>& q1,
    const std::array<double, N>& expected_p, const std::array<double, N>& expected_q) {
    std::array<double, N> p{}, q{};
    const auto result = line_segments_pair_closest_points(p0, p1, q0, q1, p.begin(), q.begin(), {}, funcs);
    BOOST_CHECK(get<0>(result.outs) == p.end());
    BOOST_CHECK(get<1>(result.outs) == q.end());
    BOOST_CALL_TEST_PROC(point_check, p, expected_p);
    BOOST_CALL_TEST_PROC(point_check, q, expected_q);
    BOOST_CALL_TEST_PROC(closest_check, p0, p1, q0, q1, funcs);
}

BOOST_AUTO_TEST_SUITE(basic_tests)
BOOST_AUTO_TEST_CASE(sanity_test) {
    constexpr std::array<double, 3> P0{0, 0, 0}, P1{1, 1, 0}, Q0{0, 1, 0}, Q1{1, 0, 0};
    std::array<double, 3> P{}, Q{};
    const auto result = line_segments_pair_closest_points(P0, P1, Q0, Q1, P.begin(), Q.begin(), {}, funcs);
    BOOST_CALL_TEST_PROC(point_check, P, point<3>({0.5, 0.5, 0}));
    BOOST_CALL_TEST_PROC(point_check, Q, point<3>({0.5, 0.5, 0}));
    BOOST_CHECK(get<0>(result.outs) == P.end());
    BOOST_CHECK(get<1>(result.outs) == Q.end());
}

BOOST_AUTO_TEST_CASE(common_cases_test) {
    BOOST_CALL_TEST_PROC(closest_points_check<2>,
        point<2>({0, 0}), point<2>({2, 0}), point<2>({1, -1}), point<2>({1, 1}),
        point<2>({1, 0}), point<2>({1, 0}));
    BOOST_CALL_TEST_PROC(closest_points_check<2>,
        point<2>({0, 0}), point<2>({1, 0}), point<2>({1, 0}), point<2>({1, 1}),
        point<2>({1, 0}), point<2>({1, 0}));
    BOOST_CALL_TEST_PROC(closest_points_check<2>,
        point<2>({0, 0}), point<2>({1, 0}), point<2>({0, 1}), point<2>({1, 1}),
        point<2>({0, 0}), point<2>({0, 1}));
    BOOST_CALL_TEST_PROC(closest_points_check<2>,
        point<2>({0, 0}), point<2>({2, 0}), point<2>({1, 1}), point<2>({1, 2}),
        point<2>({1, 0}), point<2>({1, 1}));
    BOOST_CALL_TEST_PROC(closest_points_check<2>,
        point<2>({0, 0}), point<2>({1, 0}), point<2>({2, 1}), point<2>({3, 1}),
        point<2>({1, 0}), point<2>({2, 1}));
    BOOST_CALL_TEST_PROC(closest_points_check<3>,
        point<3>({0, 0, 0}), point<3>({2, 0, 0}), point<3>({1, 1, -1}), point<3>({1, 1, 1}),
        point<3>({1, 0, 0}), point<3>({1, 1, 0}));
    BOOST_CALL_TEST_PROC(closest_points_check<3>,
        point<3>({0, 0, 0}), point<3>({1, 0, 0}), point<3>({0.2, 1, 1}), point<3>({0.8, 1, 2}),
        point<3>({0.2, 0, 0}), point<3>({0.2, 1, 1}));
    BOOST_CALL_TEST_PROC(closest_points_check<2>,
        point<2>({1, 1}), point<2>({0, 0}), point<2>({0, 1}), point<2>({1, 0}),
        point<2>({0.5, 0.5}), point<2>({0.5, 0.5}));
}

BOOST_AUTO_TEST_CASE(edge_cases_test) {
    BOOST_CALL_TEST_PROC(closest_points_check<2>,
        point<2>({1, 1}), point<2>({1, 1}), point<2>({1, 1}), point<2>({1, 1}),
        point<2>({1, 1}), point<2>({1, 1}));
    BOOST_CALL_TEST_PROC(closest_points_check<2>,
        point<2>({0, 0}), point<2>({0, 0}), point<2>({1, 0}), point<2>({1, 0}),
        point<2>({0, 0}), point<2>({1, 0}));
    BOOST_CALL_TEST_PROC(closest_points_check<2>,
        point<2>({0, 0}), point<2>({2, 0}), point<2>({1, 1}), point<2>({1, 1}),
        point<2>({1, 0}), point<2>({1, 1}));
    BOOST_CALL_TEST_PROC(closest_points_check<2>,
        point<2>({1, 1}), point<2>({1, 1}), point<2>({0, 0}), point<2>({2, 0}),
        point<2>({1, 1}), point<2>({1, 0}));
    BOOST_CALL_TEST_PROC(closest_points_check<2>,
        point<2>({0, 0}), point<2>({1, 0}), point<2>({1, 0}), point<2>({2, 0}),
        point<2>({1, 0}), point<2>({1, 0}));
    BOOST_CALL_TEST_PROC(closest_points_check<2>,
        point<2>({0, 0}), point<2>({1, 0}), point<2>({1.5, 0}), point<2>({2, 0}),
        point<2>({1, 0}), point<2>({1.5, 0}));
    BOOST_CALL_TEST_PROC(closest_points_check<2>,
        point<2>({0, 0}), point<2>({0, 0}), point<2>({0, 0}), point<2>({0, 1}),
        point<2>({0, 0}), point<2>({0, 0}));
    BOOST_CALL_TEST_PROC(closest_check<2>,
        point<2>({0, 0}), point<2>({2, 0}), point<2>({1, 0}), point<2>({3, 0}), funcs);
    BOOST_CALL_TEST_PROC(closest_check<2>,
        point<2>({0, 0}), point<2>({3, 0}), point<2>({1, 0}), point<2>({2, 0}), funcs);
    BOOST_CALL_TEST_PROC(closest_check<2>,
        point<2>({0, 0}), point<2>({10, 0}), point<2>({3, 1}), point<2>({4, 1}), funcs);
    BOOST_CALL_TEST_PROC(closest_check<2>,
        point<2>({0, 0}), point<2>({1, 0}), point<2>({0.2, 0.5}), point<2>({0.8, 0.5}), funcs);
    BOOST_CALL_TEST_PROC(closest_points_check<2>,
        point<2>({0, 0}), point<2>({1e-6, 0}), point<2>({5e-7, -1e-6}), point<2>({5e-7, 1e-6}),
        point<2>({5e-7, 0}), point<2>({5e-7, 0}));
    {
        constexpr std::array<double, 2> P0{0, 0}, P1{1e-6, 0}, Q0{5e-7, -1e-6}, Q1{5e-7, 1e-6};
        std::array<double, 2> P{}, Q{};
        line_segments_pair_closest_points(P0, P1, Q0, Q1, P.begin(), Q.begin());
        BOOST_CALL_TEST_PROC(point_check, P, point<2>({5e-7, 0}));
        BOOST_CALL_TEST_PROC(point_check, Q, point<2>({5e-7, 0}));
    }
}

BOOST_AUTO_TEST_CASE(dimension_test) {
    BOOST_CALL_TEST_PROC(closest_points_check<1>,
        point<1>({0}), point<1>({2}), point<1>({1}), point<1>({3}),
        point<1>({2}), point<1>({2}));
    BOOST_CALL_TEST_PROC(closest_points_check<1>,
        point<1>({0}), point<1>({1}), point<1>({2}), point<1>({3}),
        point<1>({1}), point<1>({2}));
    BOOST_CALL_TEST_PROC(closest_points_check<1>,
        point<1>({4}), point<1>({4}), point<1>({1}), point<1>({3}),
        point<1>({4}), point<1>({3}));
    BOOST_CALL_TEST_PROC(closest_points_check<2>,
        point<2>({0, 0}), point<2>({0, 2}), point<2>({-1, 1}), point<2>({1, 1}),
        point<2>({0, 1}), point<2>({0, 1}));
    BOOST_CALL_TEST_PROC(closest_points_check<3>,
        point<3>({0, 0, 0}), point<3>({1, 1, 0}), point<3>({0, 1, 0}), point<3>({1, 0, 0}),
        point<3>({0.5, 0.5, 0}), point<3>({0.5, 0.5, 0}));
    BOOST_CALL_TEST_PROC(closest_points_check<3>,
        point<3>({0, 0, 0}), point<3>({1, 0, 0}), point<3>({0, 1, 1}), point<3>({1, 1, 1}),
        point<3>({0, 0, 0}), point<3>({0, 1, 1}));
    BOOST_CALL_TEST_PROC(closest_points_check<4>,
        point<4>({0, 0, 0, 0}), point<4>({1, 0, 0, 0}), point<4>({0, 1, 0, 0}), point<4>({1, 1, 0, 0}),
        point<4>({0, 0, 0, 0}), point<4>({0, 1, 0, 0}));
    BOOST_CALL_TEST_PROC(closest_points_check<4>,
        point<4>({0, 0, 0, 0}), point<4>({2, 0, 0, 0}), point<4>({1, 1, 1, 1}), point<4>({1, -1, 1, 1}),
        point<4>({1, 0, 0, 0}), point<4>({1, 0, 1, 1}));
    BOOST_CALL_TEST_PROC(closest_check<4>,
        point<4>({-1, -1, -1, -1}), point<4>({1, 1, 1, 1}),
        point<4>({-1, 1, -1, 1}), point<4>({1, -1, 1, -1}), funcs);
}

BOOST_AUTO_TEST_CASE(inplace_vector_engine_test) {
    line_segments_pair_closest_points_engine<std::inplace_vector<double, 4>> engine;
    {
        constexpr std::array<double, 3> P0{0, 0, 0}, P1{1, 1, 0}, Q0{0, 1, 0}, Q1{1, 0, 0};
        std::array<double, 3> P{}, Q{};
        const auto result = line_segments_pair_closest_points(P0, P1, Q0, Q1, P.begin(), Q.begin(), engine, funcs);
        BOOST_CALL_TEST_PROC(point_check, P, point<3>({0.5, 0.5, 0}));
        BOOST_CALL_TEST_PROC(point_check, Q, point<3>({0.5, 0.5, 0}));
        BOOST_CHECK(get<0>(result.outs) == P.end());
        BOOST_CHECK(get<1>(result.outs) == Q.end());
    }
    {
        constexpr std::array<double, 2> P0{0, 0}, P1{2, 0}, Q0{1, 1}, Q1{1, 1};
        std::array<double, 2> P{}, Q{};
        const auto result = line_segments_pair_closest_points(P0, P1, Q0, Q1, P.begin(), Q.begin(), engine, funcs);
        BOOST_CALL_TEST_PROC(point_check, P, point<2>({1, 0}));
        BOOST_CALL_TEST_PROC(point_check, Q, point<2>({1, 1}));
        BOOST_CHECK(get<0>(result.outs) == P.end());
        BOOST_CHECK(get<1>(result.outs) == Q.end());
    }
    {
        constexpr std::array<double, 4> P0{0, 0, 0, 0}, P1{2, 0, 0, 0}, Q0{1, 1, 1, 1}, Q1{1, -1, 1, 1};
        std::array<double, 4> P{}, Q{};
        const auto result = line_segments_pair_closest_points(P0, P1, Q0, Q1, P.begin(), Q.begin(), engine, funcs);
        BOOST_CALL_TEST_PROC(point_check, P, point<4>({1, 0, 0, 0}));
        BOOST_CALL_TEST_PROC(point_check, Q, point<4>({1, 0, 1, 1}));
        BOOST_CHECK(get<0>(result.outs) == P.end());
        BOOST_CHECK(get<1>(result.outs) == Q.end());
    }
}
BOOST_AUTO_TEST_SUITE_END()
