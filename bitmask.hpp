#pragma once
#include <type_traits>
#include <utility>

/**
 * @file
 * @brief Utility to enable bitmask operations on an enumeration type.
 */

/// @group{enable_bitmask_on}
/// @brief An utility to automatically apply bitmask operations on specified enumeration types.
///
/// Operator overloads
/// @{

namespace utils {
    /// @brief Indicates whether bitmask operations are (automatically) enabled on an enumeration type `T`.
    ///
    /// A program may specialize `utils::enable_bitmask` to `true` or `false` for cv-unqualified program-defined enumeration types.
    /// Such specializations must be usable in constant expressions and have type `const bool`.
    template <typename E>
    requires (std::is_enum_v<E> && !std::is_const_v<E> && !std::is_volatile_v<E>)
    constexpr bool enable_bitmask = false;
}
template <typename E>
requires (utils::enable_bitmask<E>)
constexpr std::underlying_type_t<E> operator+(E e) noexcept { return std::to_underlying(e); }
template <typename E>
requires (utils::enable_bitmask<E>)
constexpr E operator&(E a, E b) noexcept { return static_cast<E>(+a & +b); }
template <typename E>
requires (utils::enable_bitmask<E>)
constexpr E& operator&=(E& a, E b) noexcept { return a = a & b; }
template <typename E>
requires (utils::enable_bitmask<E>)
constexpr E operator|(E a, E b) noexcept { return static_cast<E>(+a | +b); }
template <typename E>
requires (utils::enable_bitmask<E>)
constexpr E& operator|=(E& a, E b) noexcept { return a = a | b; }
template <typename E>
requires (utils::enable_bitmask<E>)
constexpr E operator^(E a, E b) noexcept { return static_cast<E>(+a ^ +b); }
template <typename E>
requires (utils::enable_bitmask<E>)
constexpr E& operator^=(E& a, E b) noexcept { return a = a ^ b; }
template <typename E>
requires (utils::enable_bitmask<E>)
constexpr E operator~(E e) noexcept { return ~e; }
template <typename E>
requires (utils::enable_bitmask<E>)
constexpr bool operator*(E a, E b) noexcept { return +a & +b; }
/// @}