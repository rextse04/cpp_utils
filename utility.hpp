#pragma once
#include <tuple>
#include <type_traits>
#include <utility>

/**
 * @file
 * @brief Miscellaneous utilities.
 */

namespace utils {
    /// @brief Owns a set of callables and dispatches calls to the first one that matches the arguments.
    template <typename... Fs>
    class visitor {
    private:
        std::tuple<Fs...> fs_;

        template <std::size_t Idx = 0, typename... Ts>
        static constexpr std::size_t match() noexcept {
            if constexpr (Idx == sizeof...(Fs)) {
                return -1;
            } else {
                if constexpr (std::is_invocable_v<std::tuple_element_t<Idx, std::tuple<Fs...>>, Ts...>) {
                    return Idx;
                } else {
                    return match<Idx + 1, Ts...>();
                }
            }
        }
    public:
        template <typename... Gs>
        requires (std::is_constructible_v<Fs, Gs> && ...)
        constexpr visitor(Gs&&... gs)
        noexcept((std::is_nothrow_constructible_v<Fs, Gs> && ...)):
            fs_(std::forward<Gs>(gs)...) {}

        template <typename... Ts, std::size_t Match = match<Ts...>()>
        requires (Match != -1)
        constexpr auto operator()(Ts&&... ts) const
        noexcept(noexcept(std::get<Match>(fs_)(std::forward<Ts>(ts)...))) {
            return std::get<Match>(fs_)(std::forward<Ts>(ts)...);
        }
    };
    template <typename... Gs>
    visitor(Gs&&...) -> visitor<std::decay_t<Gs>...>;

    /// @brief Enforces an action at the end of a scope using RAII semantics.
    ///
    /// The advantage of using this class over performing the action manually at the end of the scope
    /// is that RAII semantics ensure that the action is taken even if exceptions are thrown anywhere in the scope.
    /// @ctad{utilsguardctad}
    /// @tparam F: Type of the action functor.
    template <typename F>
    requires (std::is_invocable_v<F&>)
    class guard {
    private:
        [[no_unique_address]] F action_;
    public:
        /// @brief Constructs the underlying action functor with `args`.
        template <typename... Args>
        constexpr guard(Args&&... args)
        noexcept(std::is_nothrow_constructible_v<F, Args&&...>)
        requires (std::is_constructible_v<F, Args&&...>) : action_(std::forward<Args>(args)...) {}

        /// @brief The action is taken when the object is destroyed.
        constexpr ~guard() { action_(); }
    };
    /// @defgroup utilsguardctad Deduction Guides for utils::guard
    /// @{

    template <typename F>
    guard(F&&) -> guard<std::remove_reference_t<F>>;
    /// @}
}