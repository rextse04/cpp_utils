#pragma once
#include <compare>
#include <type.hpp>

/**
 * @file
 * @brief Utilites for comparison operators and comparators.
 */

namespace utils {
    /// @brief C++ standard exposition-only functor: <i>synth-three-way</i>.
    inline constexpr auto synth_three_way = []<typename T, typename U>(const T& t, const U& u)
    requires requires {
        { t < u } -> boolean_testable;
        { u < t } -> boolean_testable;
    } {
        if constexpr (std::three_way_comparable_with<T, U>) {
            return t <=> u;
        } else {
            if (t < u)
                return std::weak_ordering::less;
            if (u < t)
                return std::weak_ordering::greater;
            return std::weak_ordering::equivalent;
        }
    };
    /// @group{synth_three_way_result}
    /// @brief A [<i>TypeTrait</i>](Trait.html) that
    /// deduces the result type of the <i>synth-three-way</i> functor for types `T` and `U`.
    /// @{

    /// @brief If a three-way comparison functor cannot be synthesized, the member type alia `type` is not provided.
    template <typename T, typename U = T, typename = void>
    struct synth_three_way_result {};
    /// @brief Main specialization.
    template <typename T, typename U>
    struct synth_three_way_result<T, U, std::void_t<decltype(synth_three_way(std::declval<T&>(), std::declval<U&>()))>> {
        using type = decltype(synth_three_way(std::declval<T&>(), std::declval<U&>()));
    };
    template <typename T, typename U = T>
    using synth_three_way_result_t = synth_three_way_result<T, U>::type;
    /// @}
}