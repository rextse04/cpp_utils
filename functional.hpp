#pragma once
#include <utility>
#include <type_traits>
#include <algorithm>
#include <type.hpp>
#include <meta.hpp>
#include <fsign.hpp>

/**
 * @file
 * @brief Commonly used functors and utilities for functional programming.
 */

namespace utils {
    namespace detail {
        template <typename F, template<typename> typename ResultTrait>
        struct invocable_impl {
            template <typename... Args>
            struct is_invocable : std::is_invocable<F, Args...> {};
            template <typename... Args>
            struct invoke_result : std::invoke_result<F, Args...> {};
            template <typename Args>
            struct invoke_result_acceptable : ResultTrait<meta::reduce_t<invoke_result, Args>> {};
            template <typename Args>
            struct trait : std::conjunction<meta::reduce<is_invocable, Args>, invoke_result_acceptable<Args>> {};
        };
    }
    /// @name Functor Traits and Concepts
    /// @{

    /// @defgroup utilsis_invocable_r utils::is_invocable_r, utils::is_invocable
    /// @brief A [<i>ValueTrait</i>](Trait.html) that determines if a functor type can be called with
    /// any combination of argument types chosen from a set of types at each argument position,
    /// and produces an acceptable return type.
    ///
    /// Formally, let `ASS` be any pack of types `ASS1, ..., ASSN` such that `ASSI` belongs to `ArgSets...[I]` for @f$I\in[N]@f$,
    /// where @f$N@f$ is `sizeof...(ArgSets)`.
    /// Denote by `invoke` be the expression `std::declval<F>()(std::declval<ASS>()...)`. Then
    /// - (1) determines if `invoke` is well-formed and `ResultTrait<decltype(invoke)>::value` is convertible to `true` for all `ASS`.
    /// - (2) determines if `invoke` is well-formed for all `ASS`.
    ///
    /// The `regular` concept variant for each of the traits imposes the addition semantic requirement that
    /// `invoke` be equality-preserving.
    /// @tparam F: The functor type.
    /// @tparam ResultTrait: [<i>ValueTrait</i>](Trait.html) for checking the result of `invoke`.
    /// The program is ill-formed if `ResultTrait` does not provide a value convertible to `bool` on any instantiation.
    /// @tparam ArgSets: `utils::tuple_like` types specifying the tested argument types on each position.
    /// Any non-`utils::tuple_like` type is packed into an `std::tuple` containing only itself.
    /// @{
    // (1)
    template <typename F, template<typename> typename ResultTrait, typename... ArgSets>
    struct is_invocable_r : meta::reduce<std::conjunction, meta::map_t<
        detail::invocable_impl<F, ResultTrait>::template trait,
        meta::cartesian_product_t<meta::make_tuple_t<ArgSets>...>>> {};
    // (2)
    template <typename F, typename... ArgSets>
    struct is_invocable : is_invocable_r<F, always_true, ArgSets...> {};

    template <typename F, template<typename> typename ResultTrait, typename... ArgSets>
    constexpr bool is_invocable_r_v = is_invocable_r<F, ResultTrait, ArgSets...>::value;
    template <typename F, typename... ArgSets>
    constexpr bool is_invocable_v = is_invocable<F, ArgSets...>::value;

    template <typename F, template<typename> typename ResultTrait, typename... ArgSets>
    concept invocable_r = is_invocable_r<F, ResultTrait, ArgSets...>::value;
    template <typename F, template<typename> typename ResultTrait, typename... ArgSets>
    concept regular_invocable_r = is_invocable_r<F, ResultTrait, ArgSets...>::value;
    template <typename F, typename... ArgSets>
    concept invocable = is_invocable<F, ArgSets...>::value;
    template <typename F, typename... ArgSets>
    concept regular_invocable = is_invocable<F, ArgSets...>::value;
    /// @}
    /// @}
    /// @name Additional Functors
    /// @{

    /// @brief Constant functor.
    ///
    /// The functor takes and discards any parameters and returns a fixed value.
    /// @tparam Result: The value returned by the functor.
    /// @tparam T: Return type of the functor. `Result` is explicitly casted to `T` before being returned.
    /// If `void`, return type is automatically deduced, and no casting is performed.

    template <auto Result, typename T = void>
    struct constant {
        static constexpr T operator()(auto&&...) { return static_cast<T>(Result); }
    };
    template <auto Result>
    struct constant<Result, void> {
        static constexpr decltype(auto) operator()(auto&&...) { return Result; }
    };
    /// @group{cast}
    /// @brief Functor for perform `static_cast`.
    /// @tparam From: If `void`, parameter and return types are automatically deduced.
    /// @{

    template <typename To, typename From = void>
    struct cast {
        static constexpr To operator()(From&& from) { return static_cast<To>(std::forward<From>(from)); }
    };
    template <typename To>
    struct cast<To, void> {
        template <typename From>
        static constexpr To operator()(From&& from) { return static_cast<To>(std::forward<From>(from)); }
    };
    /// @}

#define UTILS_ASG_FUNCTOR(name, op)\
    template <typename T = void>\
    struct name {\
        static constexpr T& operator()(T& lhs, const T& rhs) {\
            return lhs op rhs;\
        }\
    };\
    template <>\
    struct name<void> {\
        template <typename L, typename R>\
        static constexpr decltype(auto) operator()(L&& lhs, R&& rhs) {\
            return std::forward<L>(lhs) op std::forward<R>(rhs);\
        }\
    };
    /// @group{plus_asg}
    /// @brief Functor for performing plus assignment.
    /// @tparam T: If `void`, parameter and return types are automatically deduced.
    /// @{

    UTILS_ASG_FUNCTOR(plus_asg, +=)
    /// @}
    /// @group{minus_asg}
    /// @brief Functor for performing minus assignment.
    /// @copydetails plus_asg
    /// @{

    UTILS_ASG_FUNCTOR(minus_asg, -=)
    /// @}
    /// @group{multiplies_asg}
    /// @brief Functor for performing multiplication assignment.
    /// @copydetails plus_asg
    /// @{

    UTILS_ASG_FUNCTOR(multiplies_asg, *=)
    /// @}
    /// @group{divides_asg}
    /// @brief Functor for performing division assignment.
    /// @copydetails plus_asg
    /// @{

    UTILS_ASG_FUNCTOR(divides_asg, /=)
    /// @}
    /// @group{modulus_asg}
    /// @brief Functor for performing modulus assignment.
    /// @copydetails plus_asg
    /// @{

    UTILS_ASG_FUNCTOR(modulus_asg, %=)
    /// @}
    /// @group{bit_and_asg}
    /// @brief Functor for performing bitwise AND assignment.
    /// @copydetails plus_asg
    /// @{

    UTILS_ASG_FUNCTOR(bit_and_asg, &=)
    /// @}
    /// @group{bit_or_asg}
    /// @brief Functor for performing bitwise OR assignment.
    /// @copydetails plus_asg
    /// @{

    UTILS_ASG_FUNCTOR(bit_or_asg, |=)
    /// @}
    /// @group{bit_xor_asg}
    /// @brief Functor for performing bitwise XOR assignment.
    /// @copydetails plus_asg
    /// @{

    UTILS_ASG_FUNCTOR(bit_xor_asg, ^=)
    /// @}
#undef UTILS_ASG_FUNCTOR
    /// @group{shift_left}
    /// @brief Functor for performing bitwise left shift.
    /// @copydetails plus_asg
    /// @{

    template <typename T = void>
    struct shift_left {
        static constexpr T operator()(const T& lhs, int rhs) {
            return lhs << rhs;
        }
    };
    template <>
    struct shift_left<void> {
        template <typename L, typename R>
        static constexpr decltype(auto) operator()(L&& lhs, R&& rhs) {
            return std::forward<L>(lhs) << std::forward<R>(rhs);
        }
    };
    /// @}
    /// @group{shift_right}
    /// @brief Functor for performing bitwise right shift.
    /// @copydetails plus_asg
    /// @{

    template <typename T = void>
    struct shift_right {
        static constexpr T operator()(const T& lhs, int rhs) {
            return lhs >> rhs;
        }
    };
    template <>
    struct shift_right<void> {
        template <typename L, typename R>
        static constexpr decltype(auto) operator()(L&& lhs, R&& rhs) {
            return std::forward<L>(lhs) >> std::forward<R>(rhs);
        }
    };
    /// @}
    /// @group{shift_left}
    /// @brief Functor for performing bitwise left shift.
    /// @copydetails plus_asg
    /// @{

    template <typename T = void>
    struct shift_left_asg {
        static constexpr T& operator()(T& lhs, int rhs) {
            return lhs <<= rhs;
        }
    };
    template <>
    struct shift_left_asg<void> {
        template <typename L, typename R>
        static constexpr decltype(auto) operator()(L&& lhs, R&& rhs) {
            return std::forward<L>(lhs) <<= std::forward<R>(rhs);
        }
    };
    /// @}

    /// @group{shift_right_asg}
    /// @brief Functor for performing bitwise right shift assignment.
    /// @copydetails plus_asg
    /// @{

    template <typename T = void>
    struct shift_right_asg {
        static constexpr T& operator()(T& lhs, int rhs) {
            return lhs >>= rhs;
        }
    };
    template <>
    struct shift_right_asg<void> {
        template <typename L, typename R>
        static constexpr decltype(auto) operator()(L&& lhs, R&& rhs) {
            return std::forward<L>(lhs) >>= std::forward<R>(rhs);
        }
    };
    /// @}

    /// @group{promote}
    /// @brief Functor for performing promotion.
    /// @copydetails plus_asg
    /// @{

    template <typename T = void>
    struct promote {
        static constexpr auto operator()(const T& arg) {
            return +arg;
        }
    };
    template <>
    struct promote<void> {
        static constexpr decltype(auto) operator()(auto&& arg) {
            return +std::forward<decltype(arg)>(arg);
        }
    };
    /// @}

    /// @group{pre_increment}
    /// @brief Functor for performing pre-increment.
    /// @copydetails plus_asg
    /// @{

    template <typename T = void>
    struct pre_increment {
        static constexpr T& operator()(T& arg) {
            return ++arg;
        }
    };
    template <>
    struct pre_increment<void> {
        static constexpr decltype(auto) operator()(auto&& arg) {
            return ++std::forward<decltype(arg)>(arg);
        }
    };
    /// @}

    /// @group{post_increment}
    /// @brief Functor for performing post-increment.
    /// @copydetails plus_asg
    /// @{

    template <typename T = void>
    struct post_increment {
        static constexpr T operator()(const T& arg) {
            return arg++;
        }
    };
    template <>
    struct post_increment<> {
        static constexpr decltype(auto) operator()(auto&& arg) {
            return std::forward<decltype(arg)>(arg)++;
        }
    };
    /// @}

    /// @group{pre_decrement}
    /// @brief Functor for performing pre-decrement.
    /// @copydetails plus_asg
    /// @{

    template <typename T = void>
    struct pre_decrement {
        static constexpr T& operator()(T& arg) {
            return --arg;
        }
    };
    template <>
    struct pre_decrement<void> {
        static constexpr decltype(auto) operator()(auto&& arg) {
            return --std::forward<decltype(arg)>(arg);
        }
    };
    /// @}

    /// @group{post_decrement}
    /// @brief Functor for performing post-decrement.
    /// @copydetails plus_asg
    /// @{

    template <typename T = void>
    struct post_decrement {
        static constexpr T operator()(const T& arg) {
            return arg--;
        }
    };
    template <>
    struct post_decrement<> {
        static constexpr decltype(auto) operator()(auto&& arg) {
            return std::forward<decltype(arg)>(arg)--;
        }
    };
    /// @}

    /// @brief Functor for performing value-initialization of an object of `T`.
    template <typename T>
    struct value_initialize {
        static constexpr T operator()() { return T(); }
    };

    /// @group{copy_construct}
    /// @brief Functor for performing copy construction of an object of `T`.
    /// @tparam T: If `void`, deduced at `operator()`.
    /// @{

    template <typename T = void>
    struct copy_construct {
        static constexpr T operator()(const T& obj) { return T(obj); }
    };
    template <>
    struct copy_construct<> {
        template <typename T>
        static constexpr T operator()(const T& obj) { return T(obj); }
    };
    /// @}

    /// @group{move_construct}
    /// @brief Functor for performing move construction of an object of `T`.
    /// @copydetails copy_construct
    /// @{

    template <typename T = void>
    struct move_construct {
        static constexpr T operator()(T&& obj) { return T(std::move(obj)); }
    };
    template <>
    struct move_construct<> {
        template <typename T>
        static constexpr T operator()(T&& obj) { return T(std::move(obj)); }
    };
    /// @}
    /// @group{pass}
    /// @brief Functor that always does nothing.
    /// @tparam Args: Parameter types accepted by the functor. If `Args` is `void`, the functor accepts variadic arguments.
    /// @{

    template <typename... Args>
    struct pass {
        static constexpr void operator()(Args&&...) {}
    };
    template <>
    struct pass<void> {
        static constexpr void operator()(auto&&...) {}
    };
    /// @}
    /// @}

    namespace detail {
        template <typename>
        struct function_decay {};
        template <typename T>
        requires requires {
            requires !std::is_same_v<std::remove_pointer_t<std::remove_cvref_t<T>>, T>;
            typename function_decay<std::remove_pointer_t<std::remove_cvref_t<T>>>::type;
        }
        struct function_decay<T> : function_decay<std::remove_pointer_t<std::remove_cvref_t<T>>> {};
        template <typename T>
        requires requires {
            requires std::is_same_v<std::remove_cv_t<T>, T>;
            typename function_decay<decltype(&T::operator())>::type;
        }
        struct function_decay<T> : function_decay<decltype(&T::operator())> {};
        template <typename R, typename... Args>
        struct function_decay<R(Args...)> { using type = R(Args...); };
        template <typename R, typename... Args>
        struct function_decay<R(Args...) noexcept> { using type = R(Args...); };
#define UTILS_FUNCTION_TYPE_DECL(qualifiers)\
        template <typename C, typename R, typename... Args>\
        struct function_decay<R(C::*)(Args...) qualifiers> { using type = R(Args...); };\
        template <typename C, typename R, typename... Args>\
        struct function_decay<R(C::*)(Args...) qualifiers noexcept> { using type = R(Args...); };\
        template <typename C, typename R, typename... Args>\
        struct function_decay<R(C::*)(Args...) qualifiers &> { using type = R(Args...); };\
        template <typename C, typename R, typename... Args>\
        struct function_decay<R(C::*)(Args...) qualifiers & noexcept> { using type = R(Args...); };\
        template <typename C, typename R, typename... Args>\
        struct function_decay<R(C::*)(Args...) qualifiers &&> { using type = R(Args...); };\
        template <typename C, typename R, typename... Args>\
        struct function_decay<R(C::*)(Args...) qualifiers && noexcept> { using type = R(Args...); };
        UTILS_FUNCTION_TYPE_DECL()
        UTILS_FUNCTION_TYPE_DECL(const)
        UTILS_FUNCTION_TYPE_DECL(volatile)
        UTILS_FUNCTION_TYPE_DECL(const volatile)
#undef UTILS_FUNCTION_TYPE_DECL
    }
    /// @name Type Utilities for Functional Programming
    /// @{

    /// @group{function_decay}
    /// @brief A [<i>TypeTrait</i>](Trait.html) which extracts underlying canonical signature `R(Args...)`
    /// from any function-like type, or a reference/pointer type to one.
    ///
    /// For any type `T`, let `D` be `std::remove_pointer_t<std::remove_cvref_t<T>>`.
    /// `utils::function_decay<T>::type`, denoted `U`, is determined by the following steps:
    /// 1. If `D` is a function type, `U` is `D`.
    /// 2. Otherwise, if `D` is a member function type, `U` is obtained by dropping the class type and cv/ref qualifiers in `D`.
    /// 3. Otherwise, if `D::operator()` is a non-template, non-overloaded member function
    /// (i.e. `&D::operator()` is well-formed),
    /// `U` is `utils::function_decay<decltype(&D::operator())>::type`.
    /// 4. Otherwise, `utils::function_decay<T>` is an empty type.
    /// @remark The canonical signature of an overloaded or templated functor cannot be determined by the trait.
    /// It is generally impossible because it may accept more than one combination of parameter types.
    /// @{

    template <typename T>
    struct function_decay : detail::function_decay<T> {};
    template <typename T>
    using function_decay_t = function_decay<T>::type;
    /// @}

    namespace detail {
        template <typename>
        struct result_of {};
        template <typename R, typename... Args>
        struct result_of<R(Args...)> { using type = R; };
    }
    /// @group{result_of}
    /// @brief A [<i>TypeTrait</i>](Trait.html) that extracts the result type from a function type.
    ///
    /// If `F` is not function type, `utils::result_of<F>` is an empty type.
    /// @{

    template <typename F>
    struct result_of : detail::result_of<F> {};
    template <typename F>
    using result_of_t = result_of<F>::type;
    /// @}
    namespace detail {
        template <typename>
        struct arguments_of {};
        template <typename R, typename... Args>
        struct arguments_of<R(Args...)> { using type = std::tuple<Args...>; };
    }
    /// @group{arguments_of}
    /// @brief A [<i>TypeTrait</i>](Trait.html) that extracts the parameter types (in a tuple) from a function type.
    ///
    /// If `F` is not function type, `utils::arguments_of<F>` is an empty type.
    /// @{

    template <typename F>
    struct arguments_of : detail::arguments_of<F> {};
    template <typename F>
    using arguments_of_t = arguments_of<F>::type;
    /// @}
    namespace detail {
        template <typename F>
        struct arity_of {};
        template <typename R, typename... Args>
        struct arity_of<R(Args...)> : std::integral_constant<std::size_t, sizeof...(Args)> {};
    }
    /// @group{arity_of}
    /// @brief A [<i>ValueTrait</i>](Trait.html) that returns the arity of a function type.
    ///
    /// If `F` is not function type, `utils::arity_of<F>` is an empty type.
    /// @{

    template <typename F>
    struct arity_of : detail::arity_of<F> {};
    template <typename F>
    constexpr auto arity_of_v = arity_of<F>::value;
    /// @}
    /// @}
}

namespace utils::fp {
    /// @name Utilities for Functional Programming
    /// @{

    /// @brief A tag type that indicates a type is an `utils::fp::tuple`.
    struct tuple_tag;
}
namespace utils::fp::detail {
    template <std::size_t Idx, typename Fs, typename F = std::tuple_element_t<Idx, Fs>>
    struct tuple_leaf {
        [[no_unique_address]] F obj;

        template <typename... Args>
        constexpr tuple_leaf(Args&&... args)
        noexcept(std::is_nothrow_constructible_v<F, Args&&...>)
        requires (std::is_constructible_v<F, Args&&...>) :
            obj(std::forward<Args>(args)...) {}
    };
    template <typename Fs, typename Idxs>
    struct tuple_impl;
    template <typename Fs, std::size_t... Idxs>
    struct tuple_impl<Fs, std::index_sequence<Idxs...>> : tuple_leaf<Idxs, Fs>... {
        using tag = tuple_tag;
        template <typename Self, typename... Args,
            typename Rs = std::tuple<std::invoke_result_t<decltype(get<Idxs>(std::declval<Self>())), Args&&...>...>>
        constexpr Rs operator()(this Self&& self, Args&&... args) {
            return {get<Idxs>(std::forward<Self>(self))(std::forward<Args>(args)...)...};
        }
    };
#define UTILS_FN_TUPLE_GET(QR)\
    template <std::size_t I, typename Fs, std::size_t... Idxs>\
    constexpr decltype(auto) get(tuple_impl<Fs, std::index_sequence<Idxs...>> QR t) noexcept {\
        return static_cast<std::tuple_element_t<I, Fs> QR>(t.tuple_leaf<I, Fs>::obj);\
    }
    UTILS_FN_TUPLE_GET(&)
    UTILS_FN_TUPLE_GET(&&)
    UTILS_FN_TUPLE_GET(const &)
    UTILS_FN_TUPLE_GET(const &&)
#undef UTILS_FN_TUPLE_GET
}
template <std::size_t I, typename Fs, std::size_t... Idxs>
struct std::tuple_element<I, utils::fp::detail::tuple_impl<Fs, std::index_sequence<Idxs...>>> :
    std::tuple_element<I, Fs> {};
template <typename Fs, std::size_t... Idxs>
struct std::tuple_size<utils::fp::detail::tuple_impl<Fs, std::index_sequence<Idxs...>>> :
    std::integral_constant<std::size_t, sizeof...(Idxs)> {};
/// @namespace utils::fp
/// @brief Utilities for functional programming dialect.
///
/// Utilities in this namespace enable a functional programming dialect,
/// which allows terse and intuitive manipulation of functors.
/// There are two main paradigms introduced by the library:
///
/// <h3>Pipeline Syntax</h3>
/// This is designed for manipulation of functors.
/// The syntax is akin to that of views in the ranges library of the standard library,
/// with the overloading of the bitwise OR operator (`|`) to simulate a pipeline.
/// Intuitively, this allows recursive application of "modifiers" (functor adaptor objects, see below),
/// encapsulated by `utils::fp::adaptor_object`s, on an underlying functor.
///
/// <h3>Composition Syntax</h3>
/// This is designed construction of new functors, usually from existing functors.
/// The syntax operates on the overloading of the bitwise right shift operator (`>>`), the comma operator (`,`),
/// and the bitwise XOR operator (`^`),
/// with the composition operator `>>` deliberately chosen to look and act like the maps-to symbol (@f$\mapsto@f$) in mathematics.
/// The syntax is designed to make functor composition intuitive and data flow explicit.
/// The following is a set of intuitions to aid comprehension of the usage of the syntax,
/// although they may not reflect the inner workings of the overloads.
/// 1. A <i>partial functor</i> is an ordered pair (@f$F@f$, @f$A@f$), where @f$F@f$ is a functor and @f$A\in\mathbb{Z}_{\geq0}@f$.
/// In code, this can be created by `F ^ arity<A>`.
/// In particular, if `A` is `(std::size_t) -1`, `F` is intended to be a variadic functor;
/// in order words, `F` is intended to accept any number of parameters.
/// 2. A <i>composition step</i> is an @f$M@f$-tuple of partial functors, where @f$M\in\mathbb{N}@f$.
/// Every composition step @f$C=((F_1,A_1),...,(F_M,A_M))@f$ identifies a functor given by
/// @f{aligned*}{
///     C:&\bigcup_{k\in\mathbb{N}_{\geq0}}T_k\rightarrow\text{std::tuple}\\
///     &(x_1,...,x_k)\mapsto\mathrm{concat}(F_1(x_1,...,x_{A_1}),...,F_M(x_{A_{M-1}+1},...,x_{A_M)),
/// }
/// where @f$T_k@f$ is the set of all tuples (in the mathematical sense) of @f$k@f$ types such that the maps-to relation is valid,
/// `(std::size_t) -1` in @f$A_1,...,A_M@f$ is first replaced by a suitable integer,
/// and @f$\mathrm{concat}@f$ is an operation which flattens `std::tuple`s.
/// 3. A <i>composition chain</i> consists of a sequence of composition steps
/// and optionally ends with a <i>composition terminator</i>.
/// Every composition chain identifies a functor, where input data is transformed, in order, by each composition step,
/// and output is produced by applying `std::get<0>` on the resulting tuple.
///
/// <h3>Functor Adaptors and Functor Adaptors Objects</h3>
/// Functor adaptors satisfy the [named requirement](FunctorAdaptor.html) of the same name.
/// A functor adaptor constructed with one or more underlying functors and is a functor itself.
/// Therefore, it can be seen as a transformation on the underlying functors.
///
/// Functor adaptor objects, on the other hand, are instances of `utils::fp::adaptor_object`,
/// usually corresponding to the same functor adaptor template.
/// When they are called as functions, another adaptor object is returned which binds to the parameters (by reference).
/// This allows it to act on functors through the pipeline syntax,
/// or composite with another functor through the composition syntax.
/// In the latter use case, the functor that participates in composition is produced by `utils::fp::identity | adaptor`,
/// so it is as if the adaptor is acting on the composition of later composition steps.
///
/// <h3>Type Constraints</h3>
/// The library guarantees that every invocation of a functor synthesized by the syntaxes introduced above
/// is either well-formed, or fails in a SFINAE-friendly manner if corresponding calls to its underlying functors
/// fail in a SFINAE-friendly manner.
/// It is also `noexcept` if and only corresponding calls to its underlying functors are `noexcept`.
///
/// <h3>Lifetime</h3>
/// There are two guiding principles in regard to lifetime in the dialect:
/// 1. Functors should be independent. In other words, it should always be defined to call a functor throughout its lifetime.
/// 2. Unnecessary copying and moving of functor parameters and results should be avoided.
///
/// A corollary of (1) is that for a functor that depends on underlying functors (such as functor adaptors),
/// either own the underlying functors,
/// or has measures that prevent the lifetime of the functor from extending beyond its underlying functors.
/// (Note that this is only a semantic requirement and does not guarantee lifetime safety:
/// C++ is inherently unsafe in regard to lifetime.
/// However, users would have to get around this by passing underlying functors that are dependent,
/// such as `std::ref` and `std::cref`, in which case the choice is explicit and its semantics obvious.)
/// The following is a summary table of whether constructs in the syntaxes introduced above are owning.
///
/// <table>
/// <tr>
///     <th>Construct</th>
///     <th>Owning</th>
///     <th>Remarks</th>
/// </tr>
/// <tr>
///     <td>Pipelined functor</td>
///     <td>Yes</td>
///     <td>This applies to all intermediate functors produced at each step in the pipeline.</td>
/// </tr>
/// <tr>
///     <td>Partial functor</td>
///     <td>No</td>
/// </tr>
/// <tr>
///     <td>Composition step</td>
///     <td>No</td>
/// </tr>
/// <tr>
///     <td>Composition chain</td>
///     <td>Yes</td>
/// </tr>
/// </table>
///
/// For non-owning constructs, references to their underlying functors are wrapped in `utils::tref`s,
/// which are not copyable nor movable.
/// This ensures that they are only usable as temporaries, whose lifetime cannot extend beyond that used to construct them.
///
/// When any of the above constructs is invoked, an invocation chain is induced,
/// where the functor calls its underlying functors, and so on.
/// To the end of principle (2), parameters and intermediate objects created by underlying functors
/// are passed through the invocation chain using forwarding references.
/// Unfortunately, a consequence of this design is that in the composition syntax,
/// composing a functor with a functor adaptor may result in a functor that returns dangling references to temporaries:
/// suppose `f`, a functor that returns a tuple of two objects,
/// is composed with `utils::fp::adaptors::drop_params<1>` to produce `g`.
/// The functor adaptor accepts forwarding references as parameters, so when `g` is invoked, they bind to the result of `f`.
/// By the definition of the functor adaptor,
/// the first element is dropped and `g` returns a forwarding reference to the second element.
/// However, the lifetime of the result of `f` is only extended to the invocation of the functor adaptor,
/// which means the returned reference is dangling.
/// To mitigate this, unless returning rvalue references is desired behavior,
/// a composition chain should always be terminated with a safe composition terminator.
/// The recommended composition terminator in the majority of scenarios is `utils::fp::end`, which forces move-construction.
///
/// <h3>Example</h3>
/// @include examples/functional/main.cpp
namespace utils::fp {
    /// @brief A type alias template that provides types that behaves as tuples of functors.
    ///
    /// Let the types in `Fs` be `F1`, ..., `FN`.
    /// `utils::tuple<Fs...>`, denoted `T`, is an implementation-defined type
    /// which is guaranteed to fulfill the following properties:
    /// 1. `T` is an aggregate type.
    /// 2. If every type in `Fs` is a structural type, `T` is a structural type.
    /// 3. An object of type `T` stores potentially-overlapping subobjects of respective types `F1`, ..., `FN`.
    /// 4. `C{arg1, ..., argN}` constructs a tuple which stores `F1{arg1}`, ..., `FN{argN}`,
    /// where `arg1`, ..., `argN` are valid initializer clauses.
    /// 5. `std::tuple_element<I, T>::type` gives `FI` for @f$I\in[N]@f$.
    /// 6. `std::tuple_size<T>::value` gives `I` with type `std::size_t`.
    /// 7. Let `t` be a (possibly cv-qualified) object of type `T`, and `r` be a reference (of any category) to `t`.
    /// `get<I>(t)` is equivalent to `std::forward_like<decltype(r)>(fI)`,
    /// where `fI` is the subobject of type `FI` in `t`, and `get` is discovered by ADL.
    /// 8. Let `t` be an expression of type (possibly cv-qualified) `T` and any value category.
    /// Suppose `arg0, ..., argM` are expressions such that `get<I>(t)(arg0, ..., argM)` is well defined and has result type `RI`,
    /// for all @f$I\in[N]@f$.
    /// Then `t(arg0, ..., argM)` is equivalent to
    /// `std::tuple<R1, ..., RN>(get<0>(t)(arg0, ..., argM), ..., get<N-1>(t)(arg0, ..., argM))`.
    /// (In short, a function call to `t` broadcasts to all functors stored within).
    /// @see utils::make_tuple, forward_as_tuple
    template <typename... Fs>
    using tuple = detail::tuple_impl<std::tuple<Fs...>, std::index_sequence_for<Fs...>>;
    /// @brief Construct an owning `utils::fp::tuple`, with automatic type deduction.
    ///
    /// `utils::unwrap_ref_decay` is applied to each of `Fs` to determine the corresponding type in the returned tuple.
    template <typename... Fs>
    constexpr tuple<unwrap_ref_decay_t<Fs>...> make_tuple(Fs&&... fs)
    noexcept((std::is_nothrow_constructible_v<unwrap_ref_decay_t<Fs>, Fs&&> && ...))
    requires (std::is_constructible_v<unwrap_ref_decay_t<Fs>, Fs&&> && ...) {
        return {std::forward<Fs>(fs)...};
    }
    namespace detail {
        template <typename Tuple, std::size_t... Idxs, typename R = tuple_impl<
            std::tuple<unwrap_ref_decay_t<std::tuple_element_t<Idxs, std::remove_reference_t<Tuple>>>...>,
            std::index_sequence<Idxs...>>>
        constexpr auto make_tuple_from_impl(Tuple&& t, std::index_sequence<Idxs...>)
        UTILS_AUTO_SIGN(R(get<Idxs>(std::forward<Tuple>(t))...), return)
    }
    /// @brief Construct an owning `utils::fp::tuple` from another tuple-like object, with automatic type deduction.
    ///
    /// `utils::unwrap_ref_decay` is applied to each element of `Tuple` to determine the corresponding type in the returned tuple.
    /// The function only participates in overload resolution if
    /// 1. `Tuple` is [<i>StructuralTupleLike</i>](TupleLike.html); and
    /// 2. constructing every element in the returned tuple from its corresponding element in `t` is well-formed.
    ///
    /// Moreover, the function is only `noexcept` if the operation described in (2) is `noexcept`.
    template <typename Tuple>
    constexpr auto make_tuple_from(Tuple&& t)
    UTILS_AUTO_SIGN(detail::make_tuple_from_impl(
        std::forward<Tuple>(t),
        std::make_index_sequence<std::tuple_size_v<std::remove_reference_t<Tuple>>>{}), return)
    /// @brief Convenience function for constructing a `utils::fp::tuple` storing forwarding references,
    /// with automatic type deduction.
    template <typename... Fs>
    constexpr tuple<Fs&&...> forward_as_tuple(Fs&&... fs) noexcept {
        return {std::forward<Fs>(fs)...};
    }

    /// @brief Functor form of `std::forward_as_tuple`.
    struct identity {
        template <typename... Args>
        static constexpr std::tuple<Args&&...> operator()(Args&&... args) noexcept { return {std::forward<Args>(args)...}; }
    };
    /// @brief A functor which produces an `std::tuple`, where each element is either move-constructed from or an lvalue-reference
    /// to the corresponding parameter.
    /// @see utils::moving_forward
    struct moving_identity {
        /// Formally, for @f$I\in[N]@f$ where @f$N@f$ is the number of parameters,
        /// there are two cases on the @f$I^\text{th}@f$ parameter:
        /// 1. if its an lvalue reference, the corresponding element in the result tuple is an identical reference;
        /// 2. otherwise, the corresponding element is constructed from the parameter,
        /// with cv-qualification reflecting that of the parameter.
        template <typename... Args>
        static constexpr std::tuple<Args...> operator()(Args&&... args)
        noexcept((std::is_nothrow_constructible_v<Args, Args&&> && ...))
        requires (std::is_constructible_v<Args, Args&&> && ...) {
            return {std::forward<Args>(args)...};
        }
    };
    /// @brief A functor which returns an `std::tuple` of decayed parameters.
    struct decaying_identity {
        template <typename... Args>
        static constexpr std::tuple<std::decay_t<Args>...> operator()(Args&&... args)
        noexcept((std::is_nothrow_constructible_v<std::decay_t<Args>, Args&&> && ...))
        requires (std::is_constructible_v<std::decay_t<Args>, Args&&> && ...) {
            return {std::forward<Args>(args)...};
        }
    };
    /// @brief A functor that accepts any number and types of parameters
    /// but always returns a const reference to the stored `std::tuple`.
    ///
    /// @ctad{fpreplacectad}
    template <typename... Ts>
    class replace : private std::tuple<Ts...> {
    public:
        /// @brief Constructors are inherited from the parent `std::tuple`.
        using std::tuple<Ts...>::tuple;
        /// @brief Returns a const reference to the parent `std::tuple`.
        constexpr const std::tuple<Ts...>& operator()(auto&&...) const noexcept { return *this; }
    };
    /// @defgroup fpreplacectad Deduction Guides for utils::fp::replace
    /// @brief Deduction guides for `utils::fp::replace` correspond exactly to that for `std::tuple`.
    /// @{

    template <typename... UTypes>
    replace(UTypes...) -> replace<UTypes...>;
    template <typename T1, typename T2>
    replace(std::pair<T1, T2>) -> replace<T1, T2>;
    template <typename Alloc, typename... UTypes>
    replace(std::allocator_arg_t, Alloc, UTypes...) -> replace<UTypes...>;
    template <typename Alloc, typename T1, typename T2>
    replace(std::allocator_arg_t, Alloc, std::pair<T1, T2>) -> replace<T1, T2>;
    template <typename Alloc, typename... UTypes>
    replace(std::allocator_arg_t, Alloc, tuple<UTypes...>) -> replace<UTypes...>;
    /// @}
    /// @brief A functor that forwards the `Idx`<sup>th</sup> parameter.
    template <std::size_t Idx>
    struct select {
        template <typename... Args>
        static constexpr decltype(auto) operator()(Args&&... args) noexcept {
            return std::get<Idx>(std::tuple<Args&&...>(std::forward<Args>(args)...));
        }
    };
    /// @defgroup fpmoving_select utils::fp::moving_select
    /// @{

    /// @brief A functor that `utils::moving_forward`s the `Idx`<sup>th</sup> parameter.
    template <std::size_t Idx>
    struct moving_select {
        template <typename... Args>
        static constexpr decltype(auto) operator()(Args&&... args)
        UTILS_AUTO_SIGN(moving_forward(std::get<Idx>(std::tuple<Args&&...>(std::forward<Args>(args)...))), return)
    };
    /// @brief Convenience compile-time constant for the composition syntax.
    inline constexpr moving_select<0> end;
    /// @}
    /// @brief A functor that copies or moves the `Idx`<sup>th</sup> parameter, based on its reference category.
    template <std::size_t Idx>
    struct decaying_select {
        template <typename... Args>
        static constexpr auto operator()(Args&&... args)
        UTILS_AUTO_SIGN(std::get<Idx>(std::tuple<Args&&...>(std::forward<Args>(args)...)), return)
    };

    /// @defgroup fparity_t utils::fp::arity_t
    /// @brief A flag type that indicates the desired arity for a functor.
    /// @tparam Arity: Desired arity.
    /// If it equals to `(std::size_t) -1`, it indicates that a functor should accept any number of parameters (variadic).
    /// @{

    template <std::size_t Arity>
    struct arity_t {};
    template <std::size_t Arity>
    inline constexpr arity_t<Arity> arity;
    inline constexpr arity_t<static_cast<std::size_t>(-1)> variadic;
    /// @}
    /// @}

    /// @name Library-Provided Functor Adaptors
    /// @{

    /// @defgroup fpmap_params utils::fp::map_params
    /// @brief A [<i>PureFunctorAdaptor</i>](FunctorAdaptor.html) which maps parameters (by index)
    /// before calling the underlying functor.
    /// @tparam F: Type of the underlying functor.
    /// @tparam Map: An `std::index_sequence` which represents the index mapping.
    /// @{

    /// @brief If `Map` is not an `std::index_sequence`, instantiation of the template is ill-formed.
    template <typename F, typename Map>
    struct map_params { static_assert(false, "Map must be an index sequence."); };
    /// @brief Main specialization.
    template <typename F, std::size_t... Map>
    struct map_params<F, std::index_sequence<Map...>> : tuple<F> {
        /// For CTAD only.
        [[no_unique_address]] std::index_sequence<Map...> map;
        /// Formally, let `f` be the underlying functor of `self`, and `a_0`, ..., `a_N` be any combination of expressions.
        /// Furthermore, let @f$S@f$ be `sizeof...(Map) - 1`, and denote `Map...[I]` by `MI` for all @f$I@f$ from 0 to @f$S@f$.
        /// Then the expression `self(a_1, ..., a_M)` is equivalent to `f(a_M0, ..., a_MS)`.
        ///
        /// If any `MI` is not between 0 and @f$N@f$, the former expression is ill-formed.
        template <typename Self, typename... Args>
        constexpr decltype(auto) operator()(this Self&& self, Args&&... args)
        UTILS_AUTO_SIGN(detail::get<0>(std::forward<Self>(self))(
            std::get<Map>(std::forward_as_tuple(std::forward<Args>(args)...))...), return)
    };
    /// @brief Explicit CTAD necessary for partial specialization.
    template <typename F, std::size_t... Map>
    map_params(tuple<F>, std::index_sequence<Map...>) -> map_params<F, std::index_sequence<Map...>>;
    /// @}
    /// @defgroup fpdrop_params utils::fp::drop_params
    /// @brief A [<i>PureFunctorAdaptor</i>](FunctorAdaptor.html) which drops the first `N` parameters
    /// before forwarding the rest to the underlying functor.
    /// @tparam F: Type of the underlying functor.
    /// @tparam N: Number of parameters dropped.
    /// @{

    template <typename F, std::size_t N>
    struct drop_params : tuple<F> {
        /// Formally, let `f` be the underlying functor of `self`, and `a_0`, ..., `a_M` be any combination of expressions.
        /// Then the expression `self(a_0, ..., a_M)` is equivalent to `f(a_N, ..., a_M)`.
        /// In particular, if `N>M`, the former expression simply calls `f` with no parameters.
        template <typename Self, typename... Args>
        constexpr decltype(auto) operator()(this Self&& self, Args&&... args)
        UTILS_AUTO_SIGN(
            map_params(fp::forward_as_tuple(detail::get<0>(std::forward<Self>(self))), make_index_range<sizeof...(Args), N>{})
            (std::forward<Args>(args)...),
        return)
    };
    /// @}

    /// @defgroup fptake_params utils::fp::take_params
    /// @brief A [<i>PureFunctorAdaptor</i>](FunctorAdaptor.html) which takes the first `N` parameters and drops the rest,
    /// before forwarding them to the underlying functor.
    /// @tparam F: Type of the underlying functor.
    /// @tparam N: Number of parameters to retain.
    /// @{

    template <typename F, std::size_t N>
    struct take_params : tuple<F> {
        /// Formally, let `f` be the underlying functor of `self`, and `a_0`, ..., `a_M` be any combination of expressions.
        /// Then the expression `self(a_0, ..., a_M)` is equivalent to `f(a_0, ..., a_S)`,
        /// where `S` is the smaller of `N` and `M`.
        template <typename Self, typename... Args>
        constexpr decltype(auto) operator()(this Self&& self, Args&&... args)
        UTILS_AUTO_SIGN(
            map_params(
                fp::forward_as_tuple(detail::get<0>(std::forward<Self>(self))),
                make_index_range<std::min(N, sizeof...(Args))>{})
            (std::forward<Args>(args)...),
        return)
    };
    /// @}

    /// @defgroup fpstride_params utils::fp::stride_params
    /// @brief A [<i>PureFunctorAdaptor</i>](FunctorAdaptor.html) which retains only the first parameter
    /// in every group of `N` parameter when forwarding them to the underlying functor.
    /// @tparam F: Type of the underlying functor.
    /// @tparam N: Size of each aforementioned group of parameters.
    /// @{

    template <typename F, std::size_t N>
    struct stride_params : tuple<F> {
        /// Formally, let `f` be the underlying functor of `self`, and `a_0`, ..., `a_M` be any combination of expressions.
        /// Then the expression `self(a_0, ..., a_M)` is equivalent to `f(a_0, a_N, ..., a_kN)`,
        /// where @f$k@f$ is the largest integer such that @f$kN<M@f$ holds.
        template <typename Self, typename... Args>
        constexpr decltype(auto) operator()(this Self&& self, Args&&... args)
        UTILS_AUTO_SIGN(
            map_params(
                fp::forward_as_tuple(detail::get<0>(std::forward<Self>(self))),
                make_index_range<sizeof...(Args), 0, N>{})
            (std::forward<Args>(args)...),
        return)
    };
    /// @}

    /// @defgroup fprepeat_params utils::fp::repeat_params
    /// @brief A [<i>PureFunctorAdaptor</i>(FunctorAdaptor.html) which repeats each parameter `N` times
    /// when calling the underlying functor.
    /// @tparam F: Type of the underlying functor.
    /// @tparam N: Number of times each parameter is repeated.
    /// @{

    template <typename F, std::size_t N>
    struct repeat_params : tuple<F> {
        /// Formally, let `f` be the underlying functor of `self`, and `a_1`, ..., `a_M` be any combination of expressions.
        /// Then the expression `self(a_1, ..., a_M)` is equivalent to `f(r_11, ..., r_1N, ..., r_M, ..., r_MN)`,
        /// where `r_IJ` is an `utils::forward_shared` reference to `a_I` for @f$I\in[M]@f$ and @f$J\in[N]@f$.
        ///
        /// The behavior is unspecified if `sizeof...(Args) * N`, if taken as multiplication of two infinite-range integers,
        /// is larger than `SIZE_MAX`.
        template <typename Self, typename... Args>
        constexpr decltype(auto) operator()(this Self&& self, Args&&... args)
        UTILS_AUTO_SIGN(
            map_params(
                fp::forward_as_tuple(detail::get<0>(std::forward<Self>(self))),
                sequence_map_t<std::make_index_sequence<sizeof...(Args) * N>, [](std::size_t idx) { return idx / N; }>{})
            (forward_shared<Args>(args)...),
        return)
    };
    /// @}

    /// @defgroup fpcycle_params utils::fp::cycle_params
    /// @brief A [<i>PureFunctorAdaptor</i>(FunctorAdaptor.html) which repeats the parameter sequence `N` times
    /// when calling the underlying functor.
    /// @{

    template <typename F, std::size_t N>
    struct cycle_params : tuple<F> {
        /// Formally, let `f` be the underlying functor of `self`, and `a_1`, ..., `a_M` be any combination of expressions.
        /// Then the expression `self(a_1, ..., a_M)` is equivalent to `f(r_11, ..., r_M1, ..., r_1N, ..., r_MN)`,
        /// where `r_IJ` is an `utils::forward_shared` reference to `a_I` for @f$I\in[M]@f$ and @f$J\in[N]@f$.
        ///
        /// The behavior is unspecified if `sizeof...(Args) * N`, if taken as multiplication of two infinite-range integers,
        /// is larger than `SIZE_MAX`.
        template <typename Self, typename... Args>
        constexpr decltype(auto) operator()(this Self&& self, Args&&... args)
        UTILS_AUTO_SIGN(
            map_params(
                fp::forward_as_tuple(detail::get<0>(std::forward<Self>(self))),
                sequence_map_t<std::make_index_sequence<sizeof...(Args) * N>, [](std::size_t idx) { return idx % N; }>{})
            (forward_shared<Args>(args)...),
        return)
    };
    /// @}

    /// @defgroup fpreverse_params utils::fp::reverse_params
    /// @brief A [<i>PureFunctorAdaptor</i>(FunctorAdaptor.html) which reverses the order of parameters
    /// before forwarding them to the underlying functor.
    /// @tparam F: Type of the underlying functor.
    /// @{

    template <typename F>
    struct reverse_params : tuple<F> {
        /// Formally, let `f` be the underlying functor of `self`, and `a_1`, ..., `a_M` be any combination of expressions.
        /// Then the expression `self(a_1, ..., a_M)` is equivalent to `f(a_M, ..., a_1)`.
        template <typename Self, typename... Args>
        constexpr decltype(auto) operator()(this Self&& self, Args&&... args)
        UTILS_AUTO_SIGN(
            map_params(
                fp::forward_as_tuple(detail::get<0>(std::forward<Self>(self))),
                make_index_range<0, sizeof...(Args) - 1, (std::size_t) -1, sizeof...(Args)>{})
            (std::forward<Args>(args)...),
        return)
    };
    /// @}

    /// @defgroup fprotate_params utils::fp::rotate_params
    /// @brief A [<i>PureFunctorAdaptor</i>](FunctorAdaptor.html) which rotates the positions of parameters
    /// before forwarding them to the underlying functor.
    /// @tparam F: Type of the underlying functor.
    /// @tparam S: A scalar value that represents the direction and number of positions to shift.
    /// Here, a positive value represents a rightward shift.
    /// @{

    template <typename F, std::ptrdiff_t S>
    struct rotate_params : tuple<F> {
        /// Formally, let `f` be the underlying functor of `self`, and `a_0`, ..., `a_M` be any combination of expressions.
        /// Then the expression `self(a_0, ..., a_M)` is equivalent to `f(r_1, ..., r_M)`,
        /// where `r_I` is a forwarding reference to `a_J` such that @f$J\in\{0,...,M\}@f$ and @f$J\equiv I+S\pmod{M}@f$
        /// for each @f$I\in\{0,...,M\}@f$.
        template <typename Self, typename... Args,
            std::size_t ES = S >= 0 ? S % sizeof...(Args) : sizeof...(Args) - -S % sizeof...(Args)>
        constexpr decltype(auto) operator()(this Self&& self, Args&&... args)
        UTILS_AUTO_SIGN(
            map_params(
                fp::forward_as_tuple(detail::get<0>(std::forward<Self>(self))),
                sequence_map_t<
                    std::make_index_sequence<sizeof...(Args)>,
                    [](std::size_t idx) { return idx >= ES ? idx - ES : sizeof...(Args) - (ES - idx); }>{})
            (std::forward<Args>(args)...),
        return)
    };
    /// @}

    namespace detail {
        template <std::size_t... Arities>
        struct arities_info {
            static constexpr std::size_t variadic = ((Arities == -1) + ...);
            static constexpr std::size_t non_variadic = (Arities + ...) + !!variadic;
            template <std::size_t ArgsN>
            using normalize = std::index_sequence<(Arities == -1) ? (ArgsN - non_variadic) : Arities...>;
        };
        template <typename T>
        constexpr decltype(auto) tuple_wrap(T&& t) noexcept {
            if constexpr (meta::is_tuple_v<std::remove_cvref_t<T>>) return std::apply(identity(), std::forward<T>(t));
            else return std::tuple<T&&>(std::forward<T>(t));
        }
        template <typename F, typename... Tuples>
        constexpr decltype(auto) apply(F&& f, Tuples&&... ts)
        UTILS_AUTO_SIGN(std::apply(std::forward<F>(f), std::tuple_cat(detail::tuple_wrap(std::forward<Tuples>(ts))...)), return)
    }
    /// @defgroup fppartition_params utils::fp::partition_params
    /// @brief A [<i>PureFunctorAdaptor</i>](FunctorAdaptor.html) which partitions parameters
    /// and distributes them to the underlying functors.
    ///
    /// The program is ill-formed if any of the following is true:
    /// 1. `Fs` is not an `utils::fp::tuple`.
    /// 2. The size of `Fs` and the parameter pack `Arities` do not match.
    /// 3. There is more than one variadic entry.
    /// @tparam Fs: A `utils::fp::tuple` of underlying functors.
    /// @tparam Arities: Pack representing the (imposed) arities of underlying functors.
    /// In particular, an arity of `(std::size_t) -1` denotes that the corresponding underlying functor takes a
    /// variable number of parameters.
    /// @{

    template <tagged<tuple_tag> Fs, std::size_t... Arities>
    requires (std::tuple_size_v<Fs> == sizeof...(Arities) && ((Arities == -1) + ...) <= 1)
    struct partition_params : Fs {
        using tag = struct composable_tag;
        /// @brief Number of parameters the transformed functor takes.
        static constexpr std::size_t arity = sizeof...(Arities);
        /// For CTAD only.
        [[no_unique_address]] std::index_sequence<Arities...> arities;
    private:
        using arities_info = detail::arities_info<Arities...>;

        template <typename Self, std::size_t FnIdx, std::size_t... ParamIdxs, typename... Args>
        constexpr decltype(auto) call_fn(this Self&& self,
            std::integral_constant<std::size_t, FnIdx>, std::index_sequence<ParamIdxs...>, std::tuple<Args...>&& args)
        UTILS_AUTO_SIGN(detail::get<FnIdx>(std::forward<Self>(self))(std::get<ParamIdxs>(std::move(args))...), return)

        template <typename Self, typename F, std::size_t... FnIdxs, std::size_t... As, std::size_t... Ends, typename... Args>
        constexpr decltype(auto) do_call_with(this Self&& self, F&& f,
            std::index_sequence<FnIdxs...>, std::index_sequence<As...>, std::index_sequence<Ends...>, std::tuple<Args...>&& args)
        UTILS_AUTO_SIGN(detail::apply(std::forward<F>(f), std::forward<Self>(self).call_fn(
            std::integral_constant<std::size_t, FnIdxs>{},
            make_index_range<Ends, Ends - As>{},
            std::move(args))...), return)
    public:
        /// Equivalent to `call_with` with `utils::fp::identity()` as the functor `f`.
        template <typename Self, typename... Args>
        constexpr auto operator()(this Self&& self, Args&&... args)
        UTILS_AUTO_SIGN(std::forward<Self>(self).call_with(identity(), std::forward<Args>(args)...), return)
        /// @brief Call a functor with the result of the underlying functor after partitioning.
        ///
        /// Formally, let @f$(a_I)@f$ be the sequence obtained by replacing the variadic element in `Arities`,
        /// if it exists, with the integer such that the sum of `(a_I)` is `sizeof...(Args)`.
        /// Define the sequence @f$(b_I=\sum_{J<I}a_J)@f$ for @f$I@f$ between 0 and `std::tuple_size_v<Fs>`
        /// Denote by `CI` the expression `std::get<I>(std::forward<Self>(self))(std::move(rs...[PI])...)`,
        /// where `PI` is an imaginary pack of `std::size_t`s from @f$b_I@f$ (inclusive) to @f$b_{I+1}@f$ (exclusive),
        /// for each valid @f$I@f$.
        /// Then a call to the function is equivalent to `std::forward<F>(f)(C1, ..., CN)`,
        /// where @f$N@f$ is `std::tuple_size_v<Fs> - 1`.
        template <typename Self, typename F, typename... Args, typename As = arities_info::template normalize<sizeof...(Args)>>
        constexpr decltype(auto) call_with(this Self&& self, F&& f, Args&&... args)
        UTILS_AUTO_SIGN(std::forward<Self>(self).do_call_with(std::forward<F>(f),
           std::make_index_sequence<std::tuple_size_v<Fs>>{}, As{}, accumulate_sequence_t<As>{},
           std::forward_as_tuple(std::forward<Args>(args)...)), return)
    };
    /// @}

    /// @defgroup fpcast_params utils::fp::cast_params
    /// @brief A [<i>PureFunctorAdaptor</i>](FunctorAdaptor.html) which performs a type conversion on each parameter,
    /// before calling the underlying functor, with the target types determined by applying `Trait` on the type of each parameter.
    ///
    /// Let `T1`, ..., `TN` be the respective types of parameters.
    /// The target type of the @f$I@f$<sup>th</sup> parameter is given by `Trait<TI>::type`.
    /// @tparam F: Type of underlying functor.
    /// @{

    template <typename F, template<typename> typename Trait>
    struct cast_params : tuple<F> {
        template <typename Self, typename... Args>
        constexpr decltype(auto) operator()(this Self&& self, Args&&... args)
        UTILS_AUTO_SIGN(detail::get<0>(std::forward<Self>(self))(
            static_cast<Trait<Args>::type>(std::forward<Args>(args))...), return)
    };
    /// @}

    namespace detail {
        template <typename Tos, typename... Is>
        struct joint_cast_params_impl {
            template <typename... Args>
            static constexpr decltype(auto) operator()(auto&& func, Args&&... args)
            UTILS_AUTO_SIGN(func(static_cast<std::tuple_element_t<Is::value, Tos>>(std::forward<Args>(args))...), return)
        };
        template <typename Tos, std::size_t... Is>
        struct joint_cast_params_impl<Tos, std::index_sequence<Is...>> :
            joint_cast_params_impl<Tos, std::integral_constant<std::size_t, Is>...> {};
    }
    /// @defgroup fpjoint_cast_params utils::fp::joint_cast_params
    /// @brief A [<i>PureFunctorAdaptor</i>](FunctorAdaptor.html) which performs a type conversion on each parameter,
    /// before calling the underlying functor, with the target types determined by applying `Trait` on the types of all parameters.
    ///
    /// Let `T1`, ..., `TN` be the respective types of parameters.
    /// The target type of the @f$I@f$<sup>th</sup> parameter is given by `std::tuple_element_t<I, Trait<T1, ..., TN>::type>`.
    /// @tparam F: Type of underlying functor.
    /// @{

    template <typename F, template<typename...> typename Trait>
    struct joint_cast_params : tuple<F> {
        template <typename Self, typename... Args, typename G = detail::joint_cast_params_impl<
            typename Trait<Args...>::type,
            std::make_index_sequence<sizeof...(Args)>
        >>
        constexpr decltype(auto) operator()(this Self&& self, Args&&... args)
        UTILS_AUTO_SIGN(G()(detail::get<0>(std::forward<Self>(self)), std::forward<Args>(args)...), return)
    };
    /// @}
    /// @defgroup fpcommon_cast_params utils::fp::common_cast_params
    /// @brief A [<i>PureFunctorAdaptor</i>](FunctorAdaptor.html) which performs a common type conversion on each parameter
    /// before calling underlying functor, with the target type determined by applying `Trait` on the types of all parameters.
    ///
    /// Let `T1`, ..., `TN` be the respective types of parameters.
    /// The common target type is given by `Trait<T1, ..., TN>::type`.
    /// @tparam F: Type of underlying functor.
    /// @{

    template <typename F, template<typename...> typename Trait>
    struct common_cast_params : tuple<F> {
        template <typename Self, typename... Args, typename To = Trait<Args...>::type>
        constexpr decltype(auto) operator()(this Self&& self, Args&&... args)
        UTILS_AUTO_SIGN(detail::get<0>(std::forward<Self>(self))(static_cast<To>(std::forward<Args>(args))...), return)
    };
    /// @}

    /// @defgroup fpcast_result utils::fp::cast_result
    /// @brief A [<i>PureFunctorAdaptor</i>](FunctorAdaptor.html) which `static_cast` the result of the underlying functor
    /// to the type obtained by applying `Trait` on the original result type.
    /// @tparam F: Type of the underlying functor.
    /// @tparam Trait: [<i>TypeTrait</i>](Trait.html).
    /// @{

    template <typename F, template<typename> typename Trait>
    struct cast_result : tuple<F> {
        /// Formally, let `f` be the underlying functor of `self`, and `a_1`, ..., `a_N` be any combination of expressions.
        /// Denote by `R` and `C` the return type of `f(a_1, ..., a_N)` and `Trait<R>::type` respectively.
        /// Then the expression `self(a_1, ..., a_N)` is equivalent to `static_cast<C>(f(a_1, ..., a_N))`.
        template <typename Self, typename... Args,
            typename FR = decltype(detail::get<0>(std::declval<Self&&>())),
            typename R = std::invoke_result_t<FR, Args&&...>,
            typename C = Trait<R>::type>
        constexpr Trait<R>::type operator()(this Self&& self, Args&&... args)
        noexcept(std::is_nothrow_invocable_v<FR, Args&&...> && is_explicitly_convertible_v<R, C>) {
            return static_cast<C>(detail::get<0>(std::forward<Self>(self))(std::forward<Args>(args)...));
        }
    };
    /// @}

    /// @defgroup fpasg_wrap utils::fp::asg_wrap
    /// @brief A [<i>PureFunctorAdaptor</i>](FunctorAdaptor.html) which turns the underlying functor into an assignment functor.
    /// @tparam F: Type of underlying functor.
    /// @tparam T: If `void`, parameter and return types are automatically deduced.
    /// @{

    template <typename F, typename T = void>
    struct asg_wrap : tuple<F> {
        template <typename Self>
        constexpr T& operator()(this Self&& self, T& lhs, const T& rhs)
        UTILS_AUTO_SIGN(lhs = detail::get<0>(std::forward<Self>(self))(lhs, rhs), return)
    };
    template <typename F>
    struct asg_wrap<F, void> : tuple<F> {
        template <typename Self, typename L, typename R>
        constexpr decltype(auto) operator()(this Self&& self, L&& lhs, R&& rhs)
        UTILS_AUTO_SIGN(std::forward<L>(lhs) = detail::get<0>(std::forward<Self>(self))(lhs, std::forward<R>(rhs)), return)
    };
    /// @}
    /// @}

    /// @name Syntax for Functional Programming Dialect
    /// @{

    /// @brief A class that stores forwarding references to parameters for
    /// deferred construction of a [<i>FunctorAdaptor</i>](FunctorAdaptor.html).
    ///
    /// An `adaptor_object` never owns the parameters it binds to to eliminate unnecessary copying or moving.
    /// As a result, operations of the class are only defined if the references the object stores are valid.
    /// As `adaptor_objects` are meant to be used in the pipeline syntax or the composition syntax
    /// (see documentation for `utils::fp`),
    /// the shortest lifetime of such references is that of references to temporaries,
    /// which spans the full pipeline or composition chain.
    ///
    /// To prevent lifetime of a bound `adaptor_object` that extends beyond a temporary
    /// (an `adaptor_object` is bound if `Args` is not an empty pack),
    /// all constructors, except the default constructor, are inaccessible outside of the class.
    /// When `Args` is not empty, the default constructor is implicitly deleted.
    /// This forces users to call `operator()` of an unbound `adaptor_object` to create a bound one.
    /// As it cannot be copied or moved from, this guarantees every bound `adaptor_object` to be a temporary.
    /// @tparam AdaptorTrait: A [<i>TypeTrait</i>](Trait.html) which returns a [<i>FunctorAdaptor</i>](FunctorAdaptor.html).
    /// @tparam Args: Types of parameters to which an instance of the class stores references.
    template <template<typename> typename AdaptorTrait, typename... Args>
    class adaptor_object : std::tuple<Args&&...> {
    private:
        using std::tuple<Args&&...>::tuple;
        constexpr adaptor_object(const adaptor_object&) noexcept = default;
        constexpr adaptor_object(adaptor_object&&) noexcept = default;
        constexpr adaptor_object& operator=(const adaptor_object&) noexcept = default;
        constexpr adaptor_object& operator=(adaptor_object&&) noexcept = default;
    public:
        /// @brief Default constructor.
        ///
        /// The constructor is only available when `Args...` is empty.
        constexpr adaptor_object() noexcept = default;
        /// @brief Pipeline operator. Constructs a functor adaptor with the functor on LHS and bound parameters.
        ///
        /// Equivalent to `Adaptor(std::forward<F>(f), args...)`, where `args` are the stored references.
        ///
        /// The program is ill-formed, no diagnostics required, if `Adaptor` is a valid type
        /// but not an instance of a [<i>FunctorAdaptor</i>](FunctorAdaptor.html).
        template <typename F, typename FD = std::decay_t<F>, typename Adaptor = AdaptorTrait<FD>::type>
        friend constexpr Adaptor operator|(F&& f, const adaptor_object& p)
        UTILS_AUTO_SIGN(std::make_from_tuple<Adaptor>(std::tuple_cat(
            std::tuple<tuple<FD>&&>(tuple<FD>(std::forward<F>(f))),
            static_cast<const std::tuple<Args&&...>&>(p)
        )), return)
        /// @brief Arity operator for `adaptor_object`.
        ///
        /// Equivalent to `(identity() | *this) ^ arity_t<Arity>{}`.
        /// See `utils::fp::operator^` for more details on the arity operator.
        ///
        /// The program is ill-formed, no diagnostic required, if `AdaptorTrait<utils::fp::identity>::type` is a valid type
        /// but not an instance of a [<i>FunctorAdaptor</i>](FunctorAdaptor.html).
        template <std::size_t Arity>
        constexpr auto operator^(arity_t<Arity>) const
        UTILS_AUTO_SIGN((identity() | *this) ^ arity_t<Arity>{}, return)
        /// @brief Function call operator. Constructs an `adaptor_object` of the same `AdaptorTrait` bound to `args`.
        ///
        /// The new instance stores forwarding references to `args`.
        /// Therefore, it can only be used during the intersection of the lifetimes of `args`.
        template <typename... PArgs>
        constexpr adaptor_object<AdaptorTrait, PArgs...> operator()(PArgs&&... args) const noexcept {
            return {std::forward<PArgs>(args)...};
        }
    };
    /// @brief A tag type that indicates a type acts as a composition step or an unterminated composition chain.
    struct composable_tag;
    /// @brief Constructs a partial functor.
    ///
    /// Recall the documentation for `utils:fp`.
    /// The returned partial functor is identified by the pair ( `f`, `Arity` ).
    /// @returns An `utils::fp::partition_params` which stores a forwarding `utils::tref` to the subject functor
    /// with the given arity.
    /// @remark A partial functor stores an `utils::tref`, instead of an ordinary reference,
    /// because `f` may be a temporary (prvalue) and a partial functor is intended to be used in a temporary context
    /// in the construction of a composition chain.
    template <typename F, std::size_t Arity>
    constexpr partition_params<tuple<tref<F&&>>, Arity> operator^(F&& f, arity_t<Arity>) noexcept {
        return {{std::forward<F>(f)}};
    }
    /// @brief Concatenate two composition steps.
    ///
    /// Recall the documentation for `utils::fp`.
    /// If `a` is identified by the (mathematical) tuple @f$((F_1,A_1),...,(F_N,A_N))@f$
    /// and `b` is identified by @f$((G_1,B_1),...,(G_M,B_M))@f$,
    /// `a,b` is identified by @f$((F_1,A_1),...,(F_N,A_N),(G_1,B_1),...,(G_M,B_M))@f$.
    /// Here, a partial functor produced by `utils::fp::operator^` is treated as a composition step
    /// that is identified by a singleton.
    /// @returns An `utils::fp::partition_params` which stores the same `utils::tref`s in `a` and `b`.
    /// @remark As shown in the signature of the function, it only accepts composition steps passed as rvalue references.
    /// This is due to the design of the composition syntax, as composition steps are only supposed to be temporaries.
    /// This is one of the safeguards, another being `utils::fp::tref`, the library set up to prevent misuse.
    template <typename... Fs, std::size_t... SA, std::size_t... As, typename... Gs, std::size_t... SB, std::size_t... Bs>
    constexpr partition_params<tuple<tref<Fs>..., tref<Gs>...>, As..., Bs...> operator,(
        partition_params<detail::tuple_impl<std::tuple<tref<Fs>...>, std::index_sequence<SA...>>, As...>&& a,
        partition_params<detail::tuple_impl<std::tuple<tref<Gs>...>, std::index_sequence<SB...>>, Bs...>&& b) noexcept {
        return {{detail::get<SA>(a).get()..., detail::get<SB>(b).get()...}};
    }
    /// @brief Converts a composition step into a composition chain.
    /// @returns An `utils::fp::partition_params` which is the same as `cs` except every underlying functor
    /// is converted to its owning counterpart obtained through `utils::unwrap_reference`.
    /// @warning The returned composition chain is unterminated, which means the returned tuple may contain dangling references.
    template <typename... Fs, std::size_t... SA, std::size_t... As>
    constexpr auto operator+(partition_params<detail::tuple_impl<std::tuple<tref<Fs>...>, std::index_sequence<SA...>>, As...>&& cs)
    -> partition_params<detail::tuple_impl<std::tuple<unwrap_reference_t<tref<Fs>>...>, std::index_sequence<SA...>>, As...> {
        return {{detail::get<SA>(cs).get()...}};
    }
    namespace detail {
        template <typename F, typename G>
        struct composition_impl {
            F f;
            G g;

            template <typename... Args>
            constexpr decltype(auto) operator()(Args&&... args) &&
            UTILS_AUTO_SIGN(std::forward<F>(f).call_with(std::forward<G>(g), std::forward<Args>(args)...), return)
        };
        template <typename F, typename G>
        composition_impl(F&&, G&&) -> composition_impl<F&&, G&&>;
        template <typename F, typename G>
        struct composition {
            using tag = std::conditional_t<is_tagged_v<composable_tag, G>, composable_tag, void>;
            F f;
            G g;
        private:
            template <typename Self, typename H, typename... Args>
            constexpr decltype(auto) call_with(this Self&& self, H&& h, Args&&... args)
            UTILS_AUTO_SIGN(std::forward_like<Self>(self.f).call_with(
                composition_impl(std::forward_like<Self>(self.g), std::forward<H>(h)),
                std::forward<Args>(args)...), return)

            template <typename P, typename Q>
            friend struct composition;
            template <typename P, typename Q>
            friend struct composition_impl;
        public:
            template <typename Self, typename... Args>
            constexpr decltype(auto) operator()(this Self&& self, Args&&... args)
            UTILS_AUTO_SIGN(composition_impl(std::forward_like<Self>(self.f), std::forward_like<Self>(self.g))
                (std::forward<Args>(args)...), return)
        };
    }
    /// @defgroup fpoperatorrightshift1 utils::fp::operator>>
    /// @brief Compose two composition steps or chains.
    ///
    /// The operator overload does the following in order:
    /// 1. If any of `f` and `g` is an `utils::fp::partition_params` whose underlying functors are borrowing,
    /// they are transformed into owning ones using `utils::fp::make_tuple_from`.
    /// 2. Returns an implementation-defined functor `h` which returns, is constrained and `noexcept` specified
    /// based on the expression `std::apply(std::forward_like<H>(g), f(std::forward<decltype(args)>(args)...))`,
    /// where `args` is the pack of parameters and `H` is the reference type to `h` at the call-site;
    /// except that the lifetime of the result of `f` is extended to match the full-expression containing the call-site.
    /// That is, for example, consider the following example:
    /// @code
    /// #include <utils/functional.hpp>
    /// #include <tuple>
    /// #include <iostream>
    ///
    /// using namespace utils;
    /// using namespace utils::fp;
    ///
    /// int f() { return 0; }
    /// const int& g(const int& n) { return n; }
    ///
    /// int main() {
    ///     const auto h = (f ^ arity<1>) >> (g ^ arity<1>);
    ///     const int n = std::get<0>(h()); // (1)
    ///     std::cout << n;
    /// }
    /// @endcode
    /// The program outputs `0` as expected without invoking undefined behavior,
    /// just as what one would expect if we replace `(1)` by `const int n = g(h())`.
    /// However, using a strict literal reading the expression above, one would expect the temporary `int` `0` from `f`
    /// to bind to `const int& n` at the call-site of `g`, the lifetime of which does not extend to the call-site of `std::get`.
    /// The lifetime guarantee thus guards against this unsafe behavior.
    /// @returns A composition chain that satisfies (2) above.
    /// @remark Compiler intrinsics are not necessary for the implementation to fulfill (2), only clever recursion.
    /// @{

    template <typename... Fs, std::size_t... As, typename... Gs, std::size_t... Bs>
    constexpr auto operator>>(
        partition_params<tuple<tref<Fs>...>, As...>&& f,
        partition_params<tuple<tref<Gs>...>, Bs...>&& g)
    UTILS_AUTO_SIGN(detail::composition(
        partition_params(make_tuple_from(static_cast<tuple<tref<Fs>...>&&>(f)), f.arities),
        partition_params(make_tuple_from(static_cast<tuple<tref<Gs>...>&&>(g)), g.arities)), return)
    template <tagged<composable_tag> F, typename... Fs, std::size_t... As>
    constexpr auto operator>>(F&& f, partition_params<tuple<tref<Fs>...>, As...>&& g)
    UTILS_AUTO_SIGN(detail::composition(
        std::forward<F>(f),
        partition_params(make_tuple_from(static_cast<tuple<tref<Fs>...>&&>(g)), g.arities)), return)
    /// This terminates the composition chain, with `g` known as the <i>chain terminator</i>.
    /// In other words, the returned implementation-defined functor is not tagged with `utils::fp::composable_tag`,
    /// unlike the other overloads.
    template <tagged<composable_tag> F, typename G>
    constexpr auto operator>>(F&& f, G&& g)
    UTILS_AUTO_SIGN(detail::composition(std::forward<F>(f), std::forward<G>(g)), return)
    /// @}
    /// @}

    /// @name Library-Provided Adaptor Objects
    /// @{

    /// @namespace utils::fp::adaptors
    /// @brief Library-provided adaptor objects.
    /// @see utils::adaptor_object
    namespace adaptors {
        namespace detail {
            template <std::size_t... Map>
            struct map_params {
                template <typename F>
                struct trait { using type = fp::map_params<F, std::index_sequence<Map...>>; };
            };
            template <std::size_t N>
            struct drop_params {
                template <typename F>
                struct trait { using type = fp::drop_params<F, N>; };
            };
            template <std::size_t N>
            struct take_params {
                template <typename F>
                struct trait { using type = fp::take_params<F, N>; };
            };
            template <std::size_t N>
            struct stride_params {
                template <typename F>
                struct trait { using type = fp::stride_params<F, N>; };
            };
            template <std::size_t N>
            struct repeat_params {
                template <typename F>
                struct trait { using type = fp::repeat_params<F, N>; };
            };
            template <std::size_t N>
            struct cycle_params {
                template <typename F>
                struct trait { using type = fp::cycle_params<F, N>; };
            };
            template <typename F>
            struct reverse_params_trait { using type = fp::reverse_params<F>; };
            template <std::ptrdiff_t S>
            struct rotate_params {
                template <typename F>
                struct trait { using type = fp::rotate_params<F, S>; };
            };
            template <template<typename> typename Trait>
            struct cast_params {
                template <typename F>
                struct trait { using type = fp::cast_params<F, Trait>; };
            };
            template <template<typename...> typename Trait>
            struct joint_cast_params {
                template <typename F>
                struct trait { using type = fp::joint_cast_params<F, Trait>; };
            };
            template <template<typename...> typename Trait>
            struct common_cast_params {
                template <typename F>
                struct trait { using type = fp::common_cast_params<F, Trait>; };
            };
            template <template<typename> typename Trait>
            struct cast_result {
                template <typename F>
                struct trait { using type = fp::cast_result<F, Trait>; };
            };
            template <typename T>
            struct asg_wrap {
                template <typename F>
                struct trait { using type = fp::asg_wrap<F, T>; };
            };
        }
        /// @ingroup fpmap_params
        /// @brief Adaptor object for `utils::fp::map_params`.
        template <std::size_t... Map>
        constexpr adaptor_object<detail::map_params<Map...>::template trait> map_params;
        /// @ingroup fpdrop_params
        /// @brief Adaptor object for `utils::fp::drop_params`.
        template <std::size_t N>
        constexpr adaptor_object<detail::drop_params<N>::template trait> drop_params;
        /// @ingroup fptake_params
        /// @brief Adaptor object for `utils::fp::take_params`.
        template <std::size_t N>
        constexpr adaptor_object<detail::take_params<N>::template trait> take_params;
        /// @ingroup fpstride_params
        /// @brief Adaptor object for `utils::fp::stride_params`.
        template <std::size_t N>
        constexpr adaptor_object<detail::stride_params<N>::template trait> stride_params;
        /// @ingroup fprepeat_params
        /// @brief Adaptor object for `utils::fp::repeat_params`.
        template <std::size_t N>
        constexpr adaptor_object<detail::repeat_params<N>::template trait> repeat_params;
        /// @ingroup fprepeat_params
        /// @brief Adaptor object for `utils::fp::cycle_params`.
        template <std::size_t N>
        constexpr adaptor_object<detail::cycle_params<N>::template trait> cycle_params;
        /// @ingroup fpreverse_params
        /// @brief Adaptor object for `utils::fp::reverse_params`.
        inline constexpr adaptor_object<detail::reverse_params_trait> reverse_params;
        /// @ingroup fprotate_params
        /// @brief Adaptor object for `utils::fp::rotate_params`.
        template <std::ptrdiff_t S>
        constexpr adaptor_object<detail::rotate_params<S>::template trait> rotate_params;
        /// @ingroup fpcast_params
        /// @brief Adaptor object for `utils:fp::cast_params`.
        template <template<typename> typename Trait>
        constexpr adaptor_object<detail::cast_params<Trait>::template trait> cast_params;
        /// @ingroup fpjoint_cast_params
        /// @brief Adaptor object for `utils::fp::joint_cast_params`.
        template <template<typename...> typename Trait>
        constexpr adaptor_object<detail::joint_cast_params<Trait>::template trait> joint_cast_params;
        /// @ingroup fpcommon_cast_params
        /// @brief Adaptor object for `utils::fp::common_cast_params`.
        template <template<typename...> typename Trait>
        constexpr adaptor_object<detail::common_cast_params<Trait>::template trait> common_cast_params;
        /// @ingroup fpcast_result
        /// @brief Adaptor object for `utils::fp::cast_result`.
        template <template<typename> typename Trait>
        constexpr adaptor_object<detail::cast_result<Trait>::template trait> cast_result;
        /// @ingroup fpasg_wrap
        /// @brief Adaptor object for `utils::fp::asg_wrap`.
        template <typename T = void>
        constexpr adaptor_object<detail::asg_wrap<T>::template trait> asg_wrap;
    }
    /// @}
}
