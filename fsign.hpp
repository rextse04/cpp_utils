#pragma once

/**
 * @file
 * @brief Provides the `UTILS_AUTO_SIGN` macro.
 */

/// @group{utils_auto_sign}
/// @brief Automatically generates `noexcept` and constraint signature based on `exp`.
/// @{

#define UTILS_AUTO_SIGN(exp, prefix, ...) UTILS_AUTO_SIGN_FULL(exp, prefix,,, __VA_OPT__(,) __VA_ARGS__)
#define UTILS_AUTO_SIGN_FULL(exp, prefix, suffix, noexcept_cond, constraint, ...)\
    noexcept(noexcept(exp) noexcept_cond) __VA_OPT__(->) __VA_ARGS__\
    requires requires { exp; constraint } {\
        prefix exp; suffix\
    }
/// @}