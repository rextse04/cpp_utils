#pragma once
#include <type_traits>
#include <utility>
#include <functional>
#include <tuple>
#include <bitmask.hpp>
#include <meta.hpp>

/**
 * @file
 * @brief Type manipulation utilities for compile-time type introspection and transformation.
 */

namespace utils {
    /// @defgroup utilstypequalifiers utils::type_qualifiers
    /// @brief Bitmask enumeration representing type qualifiers (const and volatile).
    /// @see utils::qualifiers_of
    /// @{

    enum class type_qualifiers { none = 0, c = 0b1, v = 0b10, cv = 0b11 };
    /// @brief Bitmask operations are enabled on `utils::type_qualifiers`.
    template <>
    inline constexpr bool enable_bitmask<type_qualifiers> = true;
    /// @}
    /// @defgroup utilsqualifiers_of utils::qualifiers_of
    /// @brief A [<i>ValueTrait</i>](Trait.html) that extracts the const and volatile qualifiers from a type.
    ///
    /// `T` is first stripped of its reference before the extraction.
    /// @{

    template <typename T>
    struct qualifiers_of {
    private:
        using enum type_qualifiers;
        using DT = std::remove_reference_t<T>;
    public:
        static constexpr type_qualifiers value{+c * std::is_const_v<DT> + +v * std::is_volatile_v<DT>};
    };
    template <typename T>
    constexpr type_qualifiers qualifiers_of_v = qualifiers_of<T>::value;
    /// @}

    /// @brief An enumeration type representing the value category of a reference.
    ///
    /// `none` implies that the subject type is not a reference.
    enum class value_category { none, lvalue, rvalue };
    /// @defgroup utilscategory_of utils::category_of
    /// @brief A [<i>ValueTrait</i>](Trait.html) that determine the value category of a type.
    /// @{

    template <typename T>
    struct category_of {
    private:
        using enum value_category;
    public:
        static constexpr value_category value = [] {
            if constexpr (std::is_lvalue_reference_v<T>) return lvalue;
            else if constexpr (std::is_rvalue_reference_v<T>) return rvalue;
            else return none;
        }();
    };
    template <typename T>
    constexpr value_category category_of_v = category_of<T>::value;
    /// @}

    /// @defgroup utilsapply_qualifiers utils::apply_qualifiers
    /// @brief A [<i>TypeTrait</i>](Trait.html) that applies specified qualifiers and value category to a type.
    /// @{

    template <typename T, type_qualifiers Q = qualifiers_of_v<T>, value_category C = category_of_v<T>>
    struct apply {
    private:
        using enum type_qualifiers;
        using DT = std::remove_cvref_t<T>;
        using VDT = std::conditional_t<Q * v, volatile DT, DT>;
        using CVDT = std::conditional_t<Q * c, const VDT, VDT>;
    public:
        using type = meta::type_switch_t<static_cast<std::size_t>(C), CVDT, CVDT&, CVDT&&>;
    };
    template <typename T, type_qualifiers Q = qualifiers_of_v<T>, value_category C = category_of_v<T>>
    using apply_t = apply<T, Q, C>::type;
    /// @}

    /// @defgroup utilsfollow utils::follow
    /// @brief A [<i>TypeTrait</i>](Trait.html) that applies the cv-qualifiers of a type to another type.
    ///
    /// References and the (outermost) pointer decorations of both types are first disgarded.
    /// After the application of cv-qualifiers, they are re-applied to `T`.
    /// @tparam T: Source type.
    /// @tparam U: Destination type.
    /// @see utils::like
    /// @{

    template <typename T, typename U>
    struct follow {
    private:
        using UD = std::remove_pointer_t<T>;
        using TD = std::remove_pointer_t<U>;
        using V = apply_t<TD, qualifiers_of_v<UD>>;
    public:
        using type = std::conditional_t<std::is_pointer_v<U>, std::add_pointer_t<V>, V>;
    };
    template <typename T, typename U>
    using follow_t = follow<T, U>::type;
    /// @}

    /// @defgroup utilslike utils::like
    /// @brief A [<i>TypeTrait</i>](TypeTrait.html) that applies the cv-qualifiers and value category of a type to another type.
    ///
    /// `utils::like<T, U>` is the return type of `std::forward_like<T, U>`,
    /// except that `utils::like` also considers `volatile`.
    /// @note Unlike `utils::follow`, pointer decorations of both types are not discarded before the application.
    /// @tparam T: Source type.
    /// @tparam U: Destination type.
    /// @see utils::follow
    /// @{

    template <typename T, typename U>
    struct like { using type = apply_t<U, qualifiers_of_v<T>, category_of_v<T>>; };
    template <typename T, typename U>
    using like_t = like<T, U>::type;
    /// @}

    /// @defgroup utilsis_equiv utils::is_equiv
    /// @brief A [<i>ValueTrait</i>](Trait.html) that checks if two types are equivalent.
    ///
    /// Two types are equivalent if they are the same after removing all const, volatile, and reference qualifiers.
    /// @{

    template <typename T, typename U>
    struct is_equiv : std::is_same<std::remove_cvref_t<T>, std::remove_cvref_t<U>> {};
    template <typename T, typename U>
    constexpr bool is_equiv_v = is_equiv<T, U>::value;
    template <typename T, typename Ref>
    concept equiv_to = is_equiv_v<T, Ref>;
    /// @}

    /// @defgroup utilsallcrefs utils::all_crefs
    /// @brief Provides an `std::tuple` of all possible combinations of constness and references of a type.
    /// @tparam T: The type. It is stripped of its references and cv-qualifications before the `std::tuple` is formed.
    /// @{

    template <typename T>
    struct all_crefs {
    private:
        using TD = std::remove_cvref_t<T>;
    public:
        using type = std::tuple<T&, const T&, T&&, const T&&>;
    };
    template <typename T>
    using all_crefs_t = all_crefs<T>::type;
    /// @}

    /// @defgroup utilsallcvrefs utils::all_cvrefs
    /// @brief Provides an `std::tuple` of all possible combinations of cv-qualifiers and references of a type.
    /// @tparam T: The type. It is stripped of its references and cv-qualifications before the `std::tuple` is formed.
    /// @{
    template <typename T>
    struct all_cvrefs {
    private:
        using TD = std::remove_cvref_t<T>;
    public:
        using type = std::tuple<T&, const T&, volatile T&, const volatile T&, T&&, const T&&, volatile T&&, const volatile T&&>;
    };
    template <typename T>
    using all_cvrefs_t = all_cvrefs<T>::type;
    /// @}

    namespace detail {
        template <typename T, std::size_t Idx>
        concept tuple_like_at = requires(std::tuple_element_t<Idx, T> u) {
            { get<Idx>(std::declval<T&>()) } -> std::same_as<decltype(u)&>;
            { get<Idx>(std::declval<const T&>())} -> std::same_as<const decltype(u)&>;
            { get<Idx>(std::declval<T&&>()) } -> std::same_as<decltype(u)&&>;
            { get<Idx>(std::declval<const T&&>())} -> std::same_as<const decltype(u)&&>;
        };
        template <typename, typename>
        struct is_tuple_like_impl : std::false_type {};
        template <typename T, std::size_t... Idxs>
        struct is_tuple_like_impl<T, std::index_sequence<Idxs...>> : std::bool_constant<(tuple_like_at<T, Idxs> && ...)> {};
        template <typename, typename = void>
        struct is_tuple_like : std::false_type {};
        template <typename T>
        struct is_tuple_like<const T> : is_tuple_like<T> {};
        template <typename T>
        struct is_tuple_like<volatile T> : is_tuple_like<T> {};
        template <typename T>
        struct is_tuple_like<const volatile T> : is_tuple_like<T> {};
        template <typename T>
        struct is_tuple_like<T, std::void_t<std::make_index_sequence<std::tuple_size<T>::value>>> :
            is_tuple_like_impl<T, std::make_index_sequence<std::tuple_size<T>::value>> {};
    }
    /// @defgroup utilsis_tuple_like utils::is_tuple_like
    /// @brief Named requirement: [<i>StructuralTupleLike</i>](TupleLike.html).
    /// @see utils::meta::is_tuple_like
    /// @{

    template <typename T>
    struct is_tuple_like : detail::is_tuple_like<T> {};
    template <typename T>
    constexpr bool is_tuple_like_v = is_tuple_like<T>::value;
    template <typename T>
    concept tuple_like = is_tuple_like<T>::value;
    /// @}

    /// @defgroup utilsis_template_instance utils::is_template_instance
    /// @brief A [<i>ValueTrait</i>](Trait.html) that checks if a type is an instance of a given template.
    ///
    /// The check ignores cv qualifiers and reference categories on the type being checked.
    /// @{

    template <template<typename...> typename, typename>
    struct is_template_instance : std::false_type {};
    template <template<typename...> typename Tmpl, typename... Ts>
    struct is_template_instance<Tmpl, Tmpl<Ts...>> : std::true_type {};
    template <template<typename...> typename Tmpl, typename T>
    constexpr bool is_template_instance_v = is_template_instance<Tmpl, std::remove_cvref_t<T>>::value;
    /// @}

    /// @defgroup utilsexplicitly_convertible_to utils::explicitly_convertible_to
    /// @brief A [<i>ValueTrait</i>] that determines if `From` is explicitly convertible to `To`.
    ///
    /// `From` is explicitly convertible to `To` if the expression `static_cast<To>(std::declval<From>())` is well-formed.
    /// @{

    template <typename From, typename To>
    struct is_explicitly_convertible : std::bool_constant<requires { static_cast<To>(std::declval<From>()); }> {};
    template <typename From, typename To>
    constexpr bool is_explicitly_convertible_v = is_explicitly_convertible<From, To>::value;
    template <typename From, typename To>
    concept explicitly_convertible_to = is_explicitly_convertible<From, To>::value;
    /// @}


    /// @defgroup utilssequence_map utils::sequence_map, utils::sequence_map_t
    /// @brief Apply a transformation functor to each integer in an `std::integer_sequence`.
    /// @tparam Seq: The `std::integer_sequence` to be transformed.
    /// @tparam F: A functor that accepts an element of `Seq` and transforms it into a value convertible to the original type.
    /// @{

    /// @brief If `Seq` is not an `std::integer_sequence` or `F` does not satisfy the stated requirement,
    /// instantiation gives an empty type.
    template <typename Seq, auto F>
    struct sequence_map {};
    /// @brief Main specialization.
    template <typename T, T... Ints, auto F>
    requires requires(T i) { { F(i) } -> std::convertible_to<T>; }
    struct sequence_map<std::integer_sequence<T, Ints...>, F> {
        using type = std::integer_sequence<T, F(Ints)...>;
    };
    template <typename Seq, auto F>
    using sequence_map_t = sequence_map<Seq, F>::type;
    /// @}
    namespace detail {
        template <typename T, typename U = std::make_unsigned_t<T>>
        constexpr U sequence_size(T begin, T end, T step) noexcept {
            if (end == begin || step == 0) return 0;
            if (end > begin ^ step > 0) return 0;
            U d = static_cast<U>(end) - static_cast<U>(begin);
            if (step < 0) {
                d = -d;
                step = -step;
            }
            return (d - 1) / static_cast<U>(step) + 1;
        }
    }
    /// @defgroup utilsmake_integer_range utils::make_integer_range, utils::make_index_range
    /// @brief `std::integer_sequence` generators with more settings.
    /// @{

    /// @brief Creates an `std::integer_sequence` with custom `Begin` and `Step` values.
    ///
    /// Generates a sequence [ `Begin` , `Begin+Step` , `Begin+2*Step` , ...) with `Size` elements.
    /// The sequence is empty if and only if `Size <= 0`.
    /// @tparam T The underlying integer type for the sequence.
    /// @tparam End The exclusive end value of the range.
    /// @tparam Begin The starting value of the range (default: 0).
    /// @tparam Step The step size between elements (default: 1).
    /// @tparam Size Size of the resulting sequence.
    /// Defaults to @f$\max\left\{\lceil\frac{\text{End}-\text{Begin}}{\text{Step}}\rceil,0\right\}@f$
    /// (or `0` if this does not exist),
    /// where `Begin` and `End` are taken to be signed integers of infinite range,
    /// before the result is converted to the nearest `T`.
    /// If explicitly supplied, `End` is ignored.
    template <typename T, T End, T Begin = 0, T Step = 1, T Size = detail::sequence_size<T>(Begin, End, Step)>
    using make_integer_range = sequence_map<
        std::make_integer_sequence<T, Size >= 0 ? Size : 0>,
        [](T i) { return Begin + i * Step; }>::type;
    /// @brief Same as `utils::make_integer_range`, with `T` set to `std::size_t`.
    template <std::size_t End, std::size_t Begin = 0, std::size_t Step = 1,
        std::size_t Size = detail::sequence_size<std::size_t>(Begin, End, Step)>
    using make_index_range = make_integer_range<std::size_t, End, Begin, Step, Size>;
    /// @}

    namespace detail {
        template <typename T, T, auto, typename, T...>
        struct accumulate_sequence_impl;
        template <typename T, T S, auto F, T... As, T B, T... Bs>
        struct accumulate_sequence_impl<T, S, F, std::integer_sequence<T, As...>, B, Bs...> :
            accumulate_sequence_impl<T, F(S, B), F, std::integer_sequence<T, As..., F(S, B)>, Bs...> {};
        template <typename T, T S, auto F, T... As>
        struct accumulate_sequence_impl<T, S, F, std::integer_sequence<T, As...>> {
            using type = std::integer_sequence<T, As...>;
        };
    }
    /// @group{accumulate_sequence}
    /// @brief A [<i>TypeTrait</i>](Trait.html) which performs accumulation on an `std::integer_sequence`.
    ///
    /// Formally, suppose `Seq` represents the sequence @f$(a_1,...,a_N)@f$.
    /// If the sequence is empty,
    /// `utils::accumulate_sequence<Seq, F>::type` gives an empty `std::integer_sequence` of the same underlying type;
    /// otherwise, it represents the sequence @f$(b_I\mid b_1=a_1,b_{J+1}=F(b_J,a_{J+1}))_{I\in[N]}@f$.
    /// @tparam Seq: An `std::integer_sequence`.
    /// @tparam F: The accumulator. Defaults to `std::plus{}`.
    /// @{

    /// @brief If `Seq` is not an `std::integer_sequence`, instantiation gives an empty type.
    template <typename Seq, auto F = std::plus{}>
    struct accumulate_sequence {};
    /// @brief Specialization for empty sequences.
    template <typename T, auto F>
    struct accumulate_sequence<std::integer_sequence<T>, F> { using type = std::integer_sequence<T>; };
    /// @brief Main specialization.
    template <typename T, T Int, T... Ints, auto F>
    struct accumulate_sequence<std::integer_sequence<T, Int, Ints...>, F> :
        detail::accumulate_sequence_impl<T, Int, F, std::integer_sequence<T, Int>, Ints...> {};
    template <typename Seq>
    using accumulate_sequence_t = accumulate_sequence<Seq>::type;
    /// @}

    /// @brief A [<i>ValueTrait</i>](Trait.html) that is always `true_type`, regardless of template arguments.
    /// @remark Useful as a template argument or specialization fallback.
    template <typename...>
    struct always_true : std::true_type {};

    /// @brief A [<i>ValueTrait</i>](Trait.html) that is always `false_type`, regardless of template arguments.
    /// @remark Useful as a template argument or specialization fallback.
    template <typename...>
    struct always_false : std::false_type {};

    namespace detail {
        template <typename, typename>
        struct is_tagged_impl : std::false_type {};
        template <typename Tag, typename T>
        requires requires { typename std::remove_cvref_t<T>::tag; }
        struct is_tagged_impl<Tag, T> : meta::contained_in<meta::smart_pack_t<typename std::remove_cvref_t<T>::tag>, Tag> {};
    }
    /// @defgroup utilsis_tagged utils::is_tagged
    /// @brief A [<i>ValueTrait</i>](Trait.html) that checks if `T`, after stripping cv-qualification and references,
    /// has a `tag` member alias matching or containing `Tag`.
    ///
    /// The template may be specialized to attach a tag to an existing type.
    /// This is useful if the target type is not a class type and thus cannot have member alias.
    /// However, the program is ill-formed, no diagnostics required, if the user attaches a library-defined tag to any type,
    /// unless this is explicitly allowed.
    /// @{

    template <typename Tag, typename T>
    struct is_tagged : detail::is_tagged_impl<Tag, T> {};
    template <typename Tag, typename T>
    constexpr bool is_tagged_v = is_tagged<Tag, T>::value;
    template <typename T, typename Tag>
    concept tagged = is_tagged<Tag, T>::value;
    /// @}

    namespace detail {
        template <typename B>
        concept boolean_testable_impl = std::convertible_to<B, bool>;
    }
    /// @brief C++ standard exposition-only concept: <i>boolean-testable</i>.
    template <typename B>
    concept boolean_testable = detail::boolean_testable_impl<B> && requires (B&& b) {
        { !std::forward<B>(b) } -> detail::boolean_testable_impl;
    };

    /// @brief C++ standard exposition-only concept: <i>can-reference</i>.
    template <typename T>
    concept can_reference = requires { typename std::type_identity_t<T&>; };
    /// @brief Specifies that a pointer type can be formed over `T`.
    template <typename T>
    concept can_point_to = requires { typename std::type_identity_t<T*>; };

    /// @brief Specifies that a <i>FunctionObject</i> models an operator in a mathematical structure.
    /// @tparam Op: Functor type modeling a mathematical operator @f$\square@f$
    /// @tparam R: A type modeling the output of @f$\square@f$
    /// @tparam Args: Types modeling the inputs of @f$\square@f$
    /// @note `R` and `Args` are sensitive to cv-qualification and value category.
    template <typename Op, typename R, typename... Args>
    concept operator_like = (
        std::is_object_v<Op> && std::copyable<Op> &&
        requires { { std::declval<const Op&>()(std::declval<Args>()...) } -> std::convertible_to<R>; });
    /// @brief Specifies that a <i>FunctionObject</i> is copyable and satisfies <i>Compare</i>.
    /// @tparam Op: Functor type
    /// @tparam T: The domain of `Op`
    template <typename Op, typename T>
    concept copyable_compare = std::is_object_v<Op> && std::copyable<Op> && std::strict_weak_order<const Op&, const T&, const T&>;

    /// @brief A class that cannot be copied or moved.
    ///
    /// A common use case for the class is as a base class for classes which are only supposed to live as temporaries.
    struct stale_class {
        constexpr stale_class() = default;
        stale_class(const stale_class&) = delete;
        stale_class(stale_class&&) = delete;
        stale_class& operator=(const stale_class&) = delete;
        stale_class& operator=(stale_class&&) = delete;
    };

    /// @brief A sink type that discards any arguments passed to its constructor.
    /// @remark Useful for testing, forwarding, or handling variadic arguments that should be ignored.
    struct sink {
        /// @brief The universal constructor accepts and discards any arguments.
        constexpr sink(auto&&...) noexcept {}
    };

    /// @brief A wrapper around references to temporaries.
    ///
    /// Unlike `std::reference_wrapper`, `tref` is not copy/move constructible or assignable.
    /// This design choice is deliberate: the intended use case of the class is to bind to temporaries,
    /// allowing copy/move construction or assignment would therefore make it possible to construct a
    /// `tref` whose lifetime extends beyond the object it refers to.
    ///
    /// The program is ill-formed if `T` is a not a reference type.
    ///
    /// @ctad{trefctad}
    /// @remark Despite the intended use case, it is still safe to bind a `tref` to any objects.
    /// @tparam Ref: Type of object the underlying reference refers to.
    /// @see utils::unwrap_reference
    /// @see utils::unwrap_ref_decay
    template <typename Ref>
    requires (std::is_reference_v<Ref>)
    class tref : public stale_class {
    public:
        using type = std::remove_reference_t<Ref>;
        using reference_type = Ref;
    private:
        Ref base_;
    public:
        /// @brief Binds underlying reference to `ref`.
        constexpr tref(Ref ref) noexcept : base_(static_cast<Ref>(ref)) {}
        /// @brief Implicitly convertible to the underlying reference.
        constexpr operator Ref() noexcept { return static_cast<Ref>(base_); }
        /// @brief Retrieves the underlying reference.
        ///
        /// Equivalent to `operator Ref`.
        constexpr Ref get() noexcept { return static_cast<Ref>(base_); }
        /// @brief Function call operator delegates to the referred object.
        ///
        /// This forwards `args` to the referred object, which is invoked as `Ref`.
        template <typename... Args>
        constexpr decltype(auto) operator()(Args&&... args) const
        noexcept(std::is_invocable_v<Ref, Args&&...>)
        requires (std::is_nothrow_invocable_v<Ref, Args&&...>) {
            return static_cast<Ref>(base_)(std::forward<Args>(args)...);
        }
    };
    /// @defgroup trefctad Deduction Guides for utils::tref
    /// @{

    template <typename T>
    tref(T&&) -> tref<T&&>;
    /// @}
    /// @group{unwrap_reference}
    /// @brief A [<i>TypeTrait</i>](Trait.html) that unwraps a reference wrapper type.
    ///
    /// Here, "unwrap" is used as a semantic term and does not have a formal definition.
    /// Let `Tmpl` be an imaginary class template which is parameterized on the object or reference type it stores,
    /// and `make_tmpl` be a helper function template for making `Tmpl` with automatic type deduction.
    /// For an object type `T`, `unwrap_reference<T>::type` gives the most suitable type parameter for `Tmpl`,
    /// i.e. the type that `make_tmpl(..., t, ...)` should store in regard to `t`,
    /// which is a (potentially cv-qualified) object of `T`, or a reference (of any category) thereto.
    ///
    /// The class template can be specialized for user-defined reference wrapper types.
    /// @{

    /// @brief The primary template simply returns `T`.
    template <typename T>
    struct unwrap_reference { using type = T; };
    /// @brief If `T` is an `std::reference_wrapper`, `T::type&` is returned.
    template <typename T>
    struct unwrap_reference<std::reference_wrapper<T>> { using type = T&; };
    /// @brief If `T` is an `utils::tref`, the underlying reference type is decayed.
    template <typename Ref>
    struct unwrap_reference<tref<Ref>> : std::decay<Ref> {};
    template <typename T>
    using unwrap_reference_t = unwrap_reference<T>::type;
    /// @}
    /// @group{unwrap_ref_decay}
    /// @brief A [<i>TypeTrait</i>](Trait.html) that applies `utils::unwrap_reference` on a type after decaying it.
    /// @remark Unlike `utils::unwrap_reference`, if the program adds any specializations to the class template,
    /// the program is ill-formed, no diagnostics required.
    /// @{

    template <typename T>
    struct unwrap_ref_decay : unwrap_reference<std::decay_t<T>> {};
    template <typename T>
    using unwrap_ref_decay_t = unwrap_ref_decay<T>::type;
    /// @}

    /// @brief Casts a forwarding reference to a const reference of the same category.
    /// @param ref A forwarding reference to const-qualify.
    /// @returns A const reference preserving the reference category of `ref`.
    /// @note Unlike its counterpart in the standard library (`std::as_const`), this allows a rvalue reference as input.
    template <typename T>
    constexpr const T&& as_const(T&& ref) noexcept { return static_cast<const T&&>(ref); }
    /// @brief Casts a forwarding reference to a volatile reference of the same category.
    /// @param ref A forwarding reference to volatile-qualify.
    /// @returns A volatile reference preserving the reference category `ref`.
    template <typename T>
    constexpr volatile T&& as_volatile(T&& ref) noexcept { return static_cast<volatile T&&>(ref); }
    /// @brief Casts a forwarding reference to a const volatile reference of the same category.
    /// @param ref A forwarding reference to const volatile-qualify.
    /// @returns A const volatile reference preserving the reference category of `ref`.
    template <typename T>
    constexpr const volatile T&& as_cv(T&& ref) noexcept { return static_cast<const volatile T&&>(ref); }

    /// @brief Const-qualifies a pointer.
    /// @param ptr A pointer to const-qualify.
    /// @returns A const-qualified pointer to the same type.
    template <typename T>
    constexpr const T* as_const_ptr(T* ptr) noexcept { return ptr; }
    /// @brief Volatile-qualifies a pointer.
    /// @param ptr A pointer to volatile-qualify.
    /// @returns A volatile-qualified pointer to the same type.
    template <typename T>
    constexpr volatile T* as_volatile_ptr(T* ptr) noexcept { return ptr; }
    /// @brief Const volatile-qualifies a pointer.
    /// @param ptr A pointer to const volatile-qualify.
    /// @returns A const volatile-qualified pointer to the same type.
    template <typename T>
    constexpr const volatile T* as_cv_ptr(T* ptr) noexcept { return ptr; }

    /// @brief Returns a reference to `u`, which has similar properties to `T`.
    ///
    /// Behaves like `std::forward_like`, except when `T` is not a reference,
    /// it returns an lvalue reference instead of an rvalue reference.
    /// This is useful for forwarding generic member variables of classes.
    template <typename T, typename U>
    constexpr auto&& forward_stored(U&& u) noexcept {
        constexpr auto q = qualifiers_of_v<T>;
        if (std::is_rvalue_reference_v<T>) return static_cast<apply_t<U&&, q>>(u);
        else return static_cast<apply_t<U&, q>>(u);
    }
    /// @brief Forwards `t` if it is an l-value reference, or constructs a new instance of `T` from `t` otherwise.
    ///
    /// This is useful when it is unknown whether `t` is a temporary, but lifetime safety is required.
    /// Automatic type deduction is enabled for this function because binding `t` to a temporary
    /// does not result in returning a dangling reference.
    /// @see utils::fp::moving_identity
    template <typename T>
    constexpr T moving_forward(T&& t)
    noexcept(std::is_nothrow_constructible_v<T, T&&>)
    requires (std::is_constructible_v<T, T&&>) {
        return std::forward<T>(t);
    }
    /// @group{forward_shared}
    /// @brief Forwards `t` if it is an l-value reference, adds const to it if it is an r-value reference.
    ///
    /// This is useful when an object is potentially shared by multiple entities,
    /// and it is unclear which of them should take ownership.
    /// @{

    template <typename T>
    constexpr T&& forward_shared(std::remove_reference_t<T>& t) noexcept { return static_cast<T&&>(t); }
    template <typename T>
    constexpr const T&& forward_shared(std::remove_reference_t<T>&& t) noexcept { return static_cast<const T&&>(t); }
    /// @}

    /// @brief A flag type which indicates that an object should be initialized with indeterminate values.
    inline constexpr struct indeterminate_t {} indeterminate{};
}