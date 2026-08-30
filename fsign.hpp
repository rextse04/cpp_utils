#pragma once

/**
 * @file
 * @brief Provides the `UTILS_AUTO_SIGN` macro.
 */

/// @brief Automatically generates `noexcept` and constraint signature based on `exp`.
#define UTILS_AUTO_SIGN(exp, prefix, ...)\
    noexcept(noexcept(exp)) __VA_OPT__(->) __VA_ARGS__\
    requires requires { exp; } {\
        prefix exp;\
    }