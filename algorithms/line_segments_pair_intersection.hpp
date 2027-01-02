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
    template <typename Out>
    using line_segments_pair_intersection_result = algorithm_result<bool, std::tuple<>, std::tuple<Out>>;

    template <typename V>
    struct line_segments_pair_intersection_engine {
        V D, E, W, Ps;
    };

    template <
        ranges::forward_range P0T, ranges::forward_range P1T, ranges::forward_range Q0T, ranges::forward_range Q1T,
        std::movable T = ranges::range_value_t<P0T>, std::output_iterator<T> Out,
        typename Engine = line_segments_pair_intersection_engine<std::vector<T>>,
        ordered_field_ops<T> Funcs = ordered_field_op_functors<>,
        typename Traits = ordered_field_ops_traits<T, Funcs>>
    requires (
        std::is_convertible_v<ranges::range_reference_t<P0T>, const T&> &&
        std::is_convertible_v<ranges::range_reference_t<P1T>, const T&> &&
        std::is_convertible_v<ranges::range_reference_t<Q0T>, const T&> &&
        std::is_convertible_v<ranges::range_reference_t<Q1T>, const T&>)
    constexpr line_segments_pair_intersection_result<Out> line_segments_pair_intersection(
        P0T&& P0, P1T&& P1, Q0T&& Q0, Q1T&& Q1, Out out, Engine&& engine = Engine(), Funcs funcs = Funcs()) {
        using proxy = ordered_field_proxy<Traits>;
        const auto set_minus = [&]<typename PT, typename QT>(auto& V, PT&& P, QT&& Q) {
            V.assign_range(views::zip_transform(std::bind_front(Traits::minus, funcs), std::forward<PT>(P), std::forward<QT>(Q)));
        };
        set_minus(engine.D, P1, P0);
        set_minus(engine.E, Q1, Q0);
        set_minus(engine.W, P0, Q0);

        const auto dot = [&](auto&& P, auto&& Q) -> proxy {
            return {
                funcs,
                std::transform_reduce(ranges::begin(P), ranges::end(P), ranges::begin(Q), Traits::zero(funcs),
                    std::bind_front(Traits::plus, funcs), std::bind_front(Traits::multiplies, funcs))
            };
        };
        proxy a = dot(engine.D, engine.D),
        b = dot(engine.D, engine.E),
        c = dot(engine.E, engine.E),
        d = dot(engine.D, engine.W),
        e = dot(engine.E, engine.W),
        Delta = a*c - b*b;

        const auto clamp = [&funcs](T&& x) -> proxy {
            return {funcs, const_cast<T&&>(
                ranges::clamp(x, Traits::zero(funcs), Traits::one(funcs), std::bind_front(Traits::comp, funcs)))};
        };
        const auto scale = []<typename PT, typename DT>(PT&& P, DT&& D, const proxy& s) {
            return views::zip_transform([&s](const T& x, const T& y) -> T {
                return s*y + x;
            }, std::forward<PT>(P), std::forward<DT>(D));
        };
        const auto dist_sq = [&funcs](auto&& P, auto&& Q) -> proxy {
            return {
                funcs,
                std::transform_reduce(
                    ranges::begin(P), ranges::end(P), ranges::begin(Q), Traits::zero(funcs),
                    std::bind_front(Traits::plus, funcs),
                    [&funcs](const T& x, const T& y) -> T {
                        const T dist = Traits::minus(funcs, y, x);
                        return Traits::multiplies(funcs, dist, dist);
                    })
            };
        };
        const auto write = [&](const proxy& s, const proxy& t) -> line_segments_pair_intersection_result<Out> {
            engine.Ps.assign_range(scale(P0, engine.D, s));
            if (dist_sq(engine.Ps, scale(Q0, engine.E, t)) > Traits::epsilon(funcs))
                return {true, {}, ranges::move(engine.Ps, std::move(out)).out};
            else
                return {false, {}, std::move(out)};
        };
        if (Delta > Traits::epsilon(funcs)) {
            proxy s = clamp((b * e - c * d) / Delta),
            t = clamp((a * e - b * d) / Delta);
            if (s <= Traits::zero(funcs) || s >= Traits::one(funcs)) {
                t = clamp((s*b + e) / c);
            } else if (t <= Traits::zero(funcs) || t >= Traits::one(funcs)) {
                s = clamp((t*b - d) / a);
            }
            return write(s, t);
        } else {
            const auto dist_sq_at = [&](const proxy& s) -> std::tuple<proxy, proxy> {
                proxy t = c > Traits::epsilon(funcs) ? clamp((s*b + e) / c) : c.zero();
                return {
                    std::move(t),
                    dist_sq(scale(P0, engine.D, s), scale(Q0, engine.E, (s * b + e) / c))
                };
            };
            const auto [t0, d0] = dist_sq_at({funcs, Traits::zero(funcs)});
            const auto [t1, d1] = dist_sq_at({funcs, Traits::one(funcs)});
            if (d0 < d1) return write({funcs, Traits::zero(funcs)}, t0);
            else return write({funcs, Traits::one(funcs)}, t1);
        }
    }
}