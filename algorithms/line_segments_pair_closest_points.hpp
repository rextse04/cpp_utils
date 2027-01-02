#pragma once
#include <tuple>
#include <concepts>
#include <vector>
#include <functional>
#include <numeric>
#include <algorithm>
#include <algorithms/type.hpp>
#include <ranges.hpp>

namespace utils {
    /// @brief Return type of `utils::line_segments_pair_closest_points`.
    template <typename InP0, typename InP1, typename InQ0, typename InQ1, typename OutP, typename OutQ>
    using line_segments_pair_closest_points_result = algorithm_result<std::monostate,
        std::tuple<InP0, InP1, InQ0, InQ1>,
        std::tuple<OutP, OutQ>>;

    /// @brief A structure holding data structures used by `utils::line_segments_pair_closest_points`.
    ///
    /// The structure holds three intermediate points/vectors during calculation.
    ///
    /// Let `T` be the corresponding template parameter of the algorithm.
    /// The behavior is ill-formed, no diagnostics required, if any of the following does not hold:
    /// 1. `V` is a <i>SequenceContainer</i> (potentially without optional operations)
    /// and `std::remove_reference_t<V>::value_type` is `T`.
    /// 2. `T` is <i>EmplaceConstructible</i> into `V`.
    template <typename V>
    struct line_segments_pair_closest_points_engine {
        V D, E, W;
    };

    /// @brief Find the closest pair of points on two line segments.
    ///
    /// Let @f$K@f$ be the ordered field represented by `Funcs`.
    /// Given line segments @f$P_0P_1@f$ and @f$Q_0Q_1@f$ in @f$K^d@f$ for some @f$d\in\mathbb{N}@f$,
    /// the function finds a pair of points @f$P@f$ and @f$Q@f$ on the respective line segments such that
    /// there is no other pair of points between which the distance is smaller than @f$||PQ||@f$.
    ///
    /// The behavior is undefined if any of the following does not hold:
    /// 1. `std::ranges::distance(P0) == std::ranges::distance(P1) == std::ranges::distance(Q0) == std::ranges::distance(Q1)`.
    /// In other words, the dimensions of the given endpoints must match @f$d@f$.
    /// 2. [ `P`, `P+d` ) and [ `Q`, `Q+d` ) are valid ranges, where `d` is the value in (1).
    /// 3. `engine` provides the interface and satisfies the semantics of `utils::line_segments_pair_closest_points_engine`.
    /// @param P0, P1: Endpoint of the first line segment.
    /// @param Q0, Q1: Endpoint of the second line segment.
    /// @param P: Output iterator for writing @f$P@f$.
    /// @param Q: Output iterator for writing @f$Q@f$.
    /// @param engine: A structure holding data structures used by the algorithm.
    /// @param funcs: A `utils::ordered_field_ops` holding ordered field operations.
    template <
        ranges::forward_range P0T, ranges::forward_range P1T, ranges::forward_range Q0T, ranges::forward_range Q1T,
        std::movable T = ranges::range_value_t<P0T>, std::output_iterator<T> OutP, std::output_iterator<T> OutQ,
        typename Engine = line_segments_pair_closest_points_engine<std::vector<T>>,
        ordered_field_ops<T> Funcs = ordered_field_op_functors<>>
    requires (
        std::is_convertible_v<ranges::range_reference_t<P0T>, const T&> &&
        std::is_convertible_v<ranges::range_reference_t<P1T>, const T&> &&
        std::is_convertible_v<ranges::range_reference_t<Q0T>, const T&> &&
        std::is_convertible_v<ranges::range_reference_t<Q1T>, const T&>)
    constexpr auto line_segments_pair_closest_points(
        P0T&& P0, P1T&& P1, Q0T&& Q0, Q1T&& Q1, OutP P, OutQ Q, Engine&& engine = Engine(), Funcs funcs = Funcs())
    -> line_segments_pair_closest_points_result<
        ranges::sentinel_t<P0T>, ranges::sentinel_t<P1T>, ranges::sentinel_t<Q0T>, ranges::sentinel_t<Q1T>, OutP, OutQ> {
        using Traits = ordered_field_ops_traits<T, Funcs>;
        using proxy = ordered_field_proxy<Traits>;

        const auto set_minus = [&]<typename PT, typename QT>(auto& V, PT&& A, QT&& B) {
            V.assign_range(views::zip_transform(std::bind_front(Traits::minus, funcs), std::forward<PT>(A), std::forward<QT>(B)));
        };
        set_minus(engine.D, P1, P0);
        set_minus(engine.E, Q1, Q0);
        set_minus(engine.W, P0, Q0);

        const auto dot = [&](auto&& A, auto&& B) -> proxy {
            return {
                funcs,
                std::transform_reduce(ranges::begin(A), ranges::end(A), ranges::begin(B), Traits::zero(funcs),
                    std::bind_front(Traits::plus, funcs), std::bind_front(Traits::multiplies, funcs))
            };
        };
        proxy a = dot(engine.D, engine.D),
        b = dot(engine.D, engine.E),
        c = dot(engine.E, engine.E),
        d = dot(engine.D, engine.W),
        e = dot(engine.E, engine.W),
        Delta = a*c - b*b,
        eps(funcs, Traits::epsilon(funcs));

        const auto clamp = [&funcs](T&& x) -> proxy {
            return {funcs, const_cast<T&&>(
                ranges::clamp(x, Traits::zero(funcs), Traits::one(funcs), std::bind_front(Traits::comp, funcs)))};
        };
        const auto out_of_range = [&funcs](const proxy& p) { return p <= Traits::zero(funcs) || p >= Traits::one(funcs); };
        const auto proj_t = [&](const proxy& s) -> proxy { return clamp((s*b + e) / c); };
        const auto proj_s = [&](const proxy& t) -> proxy { return clamp((t*b - d) / a); };
        const auto scale = []<typename PT, typename DT>(PT&& P, DT&& D, const proxy& s) {
            return views::zip_transform([&s](const T& x, const T& y) -> T {
                return s*y + x;
            }, std::forward<PT>(P), std::forward<DT>(D));
        };
        const auto dist_sq = [&funcs](auto&& A, auto&& B) -> proxy {
            return {
                funcs,
                std::transform_reduce(
                    ranges::begin(A), ranges::end(A), ranges::begin(B), Traits::zero(funcs),
                    std::bind_front(Traits::plus, funcs),
                    [&funcs](const T& x, const T& y) -> T {
                        const T dist = Traits::minus(funcs, y, x);
                        return Traits::multiplies(funcs, dist, dist);
                    })
            };
        };
        const auto write = [&](const proxy& s, const proxy& t)
        -> line_segments_pair_closest_points_result<
            ranges::sentinel_t<P0T>, ranges::sentinel_t<P1T>, ranges::sentinel_t<Q0T>, ranges::sentinel_t<Q1T>, OutP, OutQ> {
            return {{},
                {ranges::end(P0), ranges::end(P1), ranges::end(Q0), ranges::end(Q1)},
                {ranges::move(scale(P0, engine.D, s), P).out, ranges::move(scale(Q0, engine. E, t), Q).out}
            };
        };
        if (Delta > eps * eps * eps * eps) {
            proxy s = clamp((b*e - c*d) / Delta),
            t = clamp((a*e - b*d) / Delta);
            if (out_of_range(s)) {
                t = proj_t(s);
                if (out_of_range(t)) {
                    s = proj_s(t);
                }
            } else {
                s = proj_s(t);
                if (out_of_range(s)) {
                    t = proj_t(s);
                }
            }
            return write(s, t);
        } else {
            const auto safe_proj_t = [&](const proxy& s) -> proxy { return c > eps ? proj_t(s) : c.zero(); };
            const auto safe_proj_s = [&](const proxy& t) -> proxy { return a > eps ? proj_s(t) : a.zero(); };
            proxy best_s = a.zero(), best_t = safe_proj_t(best_s),
            best_dist_sq = dist_sq(scale(P0, engine.D, best_s), scale(Q0, engine.E, best_t));
            const auto consider = [&](proxy&& s, proxy&& t) -> void {
                proxy dist_sq_st = dist_sq(scale(P0, engine.D, s), scale(Q0, engine.E, t));
                if (dist_sq_st < best_dist_sq) {
                    best_s = std::move(s);
                    best_t = std::move(t);
                    best_dist_sq = std::move(dist_sq_st);
                }
            };
            consider(a.one(), safe_proj_t(a.one()));
            consider(safe_proj_s(c.zero()), c.zero());
            consider(safe_proj_s(c.one()), c.one());
            return write(best_s, best_t);
        }
    }
}