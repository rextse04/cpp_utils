#pragma once
#include <tuple>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

/**
 * @file
 * @brief Useful utilities for template metaprogramming.
 */
namespace utils::meta {
    namespace detail {
        template <typename>
        struct is_tuple : std::false_type {};
        template <typename T>
        struct is_tuple<const T> : is_tuple<T> {};
        template <typename T>
        struct is_tuple<volatile T> : is_tuple<T> {};
        template <typename T>
        struct is_tuple<const volatile T> : is_tuple<T> {};
        template <typename... Ts>
        struct is_tuple<std::tuple<Ts...>> : std::true_type {};
    }
    /// @defgroup metais_tuple utils::meta::is_tuple
    /// @brief A [<i>ValueTrait</i>](Trait.html) that checks if `T`, after stripping cv-qualification, is an `std::tuple`.
    /// @see utils::is_tuple_like
    /// @{

    template <typename T>
    struct is_tuple : detail::is_tuple<T> {};
    template <typename T>
    constexpr bool is_tuple_v = is_tuple<T>::value;
    /// @}

    namespace detail {
        template <typename, typename, typename = void>
        struct is_tuple_like_impl : std::false_type {};
        template <typename T, std::size_t... Idxs>
        struct is_tuple_like_impl<T, std::index_sequence<Idxs...>,
            std::void_t<typename std::tuple_element<Idxs, T>::type...>> : std::true_type {};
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
    /// @defgroup metais_tuple_like utils::is_tuple_like
    /// @brief Checks if a type, after stripping cv-qualification, is [<i>TupleLike</i>](TupleLike.html).
    /// @see utils::is_tuple_like
    /// @see utils::is_tuple
    /// @{

    template <typename T>
    struct is_tuple_like : detail::is_tuple_like<T> {};
    template <typename T>
    constexpr bool is_tuple_like_v = is_tuple_like<T>::value;
    template <typename T>
    concept tuple_like = is_tuple_like<T>::value;
    /// @}

    /// @defgroup metapack utils::meta::pack
    /// @brief A [<i>TypeTrait</i>](Trait.html) that wraps a parameter pack into a `std::tuple`.
    /// @{

    template <typename... Ts>
    struct pack { using type = std::tuple<Ts...>; };
    template <typename... Ts>
    using pack_t = pack<Ts...>::type;
    /// @}

    /// @defgroup metasmart_pack utils::meta::smart_pack
    /// @brief A [<i>TypeTrait</i>](Trait.html) that wraps a parameter pack into an `std::tuple`,
    /// unless exactly one `std::tuple` is given.
    /// @{

    template <typename... Ts>
    struct smart_pack { using type = std::tuple<Ts...>; };
    template <typename... Ts>
    struct smart_pack<std::tuple<Ts...>> { using type = std::tuple<Ts...>; };
    template <typename... Ts>
    using smart_pack_t = smart_pack<Ts...>::type;
    /// @}

    namespace detail {
        template <typename T, typename IdxSeq>
        struct make_tuple;
        template <typename T, std::size_t... Idxs>
        struct make_tuple<T, std::index_sequence<Idxs...>> {
            using type = std::tuple<std::tuple_element_t<Idxs, T>...>;
        };
    }
    /// @defgroup metamake_tuple utils::meta::make_tuple
    /// @brief A [<i>TypeTrait</i>](Trait.html) that turns any type into a tuple.
    /// 
    /// If `T` is `utils::tuple_like`, the equivalent `std::tuple` type is provided.
    /// Otherwise, `std::tuple<T>` is provided.
    /// @{

    template <typename T>
    struct make_tuple { using type = std::tuple<T>; };
    template <tuple_like T>
    struct make_tuple<T> : detail::make_tuple<T, std::make_index_sequence<std::tuple_size_v<T>>> {};
    template <typename T>
    using make_tuple_t = make_tuple<T>::type;
    /// @}

    /// @defgroup metatype_switch meta::type_switch
    /// @brief A [<i>TypeTrait</i>](TypeTrait.html) that gives the type at the given index.
    ///
    /// Negative indices are not supported.
    /// @{

    template <std::size_t Idx, typename... Ts>
    struct type_switch { using type = Ts...[Idx]; };
    template <std::size_t Idx, typename... Ts>
    using type_switch_t = type_switch<Idx, Ts...>::type;
    /// @}

    /// @defgroup metaactual_index utils::meta::actual_index
    /// @brief A [<i>ValueTrait</i>](Trait.html) that calculates a normalized index (in @f$ [0, N)@f$)
    /// from a possibly negative index `Idx`
    /// and a `utils::tuple_like` type `Tuple` of size `N`.
    /// @{

    template <tuple_like Tuple, std::ptrdiff_t Idx>
    struct actual_index : std::integral_constant<std::size_t, (Idx >= 0) ? Idx : (Idx + std::tuple_size_v<Tuple>)> {};
    template <tuple_like Tuple, std::ptrdiff_t Idx>
    constexpr std::size_t actual_index_v = actual_index<Tuple, Idx>::value;
    /// @}

    /// @defgroup metaat utils::meta::at
    /// @brief A [<i>TypeTrait</i>](Trait.html) that is similar to `std::tuple_element` but also accepts negative `Idx`.
    /// @{

    template <tuple_like Tuple, std::ptrdiff_t Idx>
    struct at {
        using type = std::tuple_element_t<actual_index_v<Tuple, Idx>, Tuple>;
    };
    template <tuple_like Tuple, std::ptrdiff_t Idx>
    using at_t = at<Tuple, Idx>::type;
    /// @}

    /// @defgroup metasearch utils::meta::search
    /// @brief A [<i>ValueTrait</i>](Trait.html) that finds the first index `Idx` in [ `Begin` , `End` ) such that
    /// `PredTrait<at_t<Tuple, Idx>, T>::value` is true.
    ///
    /// If such an element does not exist, `End` is returned.
    /// @{

    template <tuple_like Tuple, typename T, template<typename, typename> typename PredTrait = std::is_same,
        std::ptrdiff_t Begin = 0, std::ptrdiff_t End = std::tuple_size_v<Tuple>>
    struct search : std::integral_constant<std::size_t, PredTrait<at_t<Tuple, Begin>, T>::value
        ? Begin
        : search<Tuple, T, PredTrait, Begin + 1, End>::value> {};
    template <tuple_like Tuple, typename T, template<typename, typename> typename PredTrait, std::ptrdiff_t End>
    struct search<Tuple, T, PredTrait, End, End> : std::integral_constant<std::size_t, actual_index_v<Tuple, End>> {};
    template <tuple_like Tuple, typename T, template<typename, typename> typename PredTrait = std::is_same>
    constexpr std::size_t search_v = search<Tuple, T, PredTrait>::value;
    template <tuple_like Tuple, typename T>
    struct search_trait : search<Tuple, T> {};
    /// @}

    /// @defgroup metacontained_in utils::meta::contained_in
    /// @brief A [<i>ValueTrait</i>](Trait.html) that checks if there exists an index `Idx` in @f$ [\text{Begin},\text{End})@f$
    /// such that `PredTrait<at_t<Tuple, Idx>, T>::value` is true.
    /// @{

    template <tuple_like Tuple, typename T, template<typename, typename> typename PredTrait = std::is_same,
        std::ptrdiff_t Begin = 0, std::ptrdiff_t End = std::tuple_size_v<Tuple>>
    struct contained_in :
        std::bool_constant<search<Tuple, T, PredTrait, Begin, End>::value != actual_index_v<Tuple, End>> {};
    template <tuple_like Tuple, typename T, template<typename, typename> typename PredTrait = std::is_same>
    constexpr bool contained_in_v = contained_in<Tuple, T, PredTrait>::value;
    template <tuple_like Tuple, typename T>
    struct contained_in_trait : contained_in<Tuple, T> {};
    /// @}

    namespace detail {
        template <typename Tuple1, typename Tuple2, std::size_t Idx>
        struct concat_fetch : std::tuple_element<Idx, Tuple1> {};
        template <typename Tuple1, typename Tuple2, std::size_t Idx>
        requires (Idx >= std::tuple_size_v<Tuple1>)
        struct concat_fetch<Tuple1, Tuple2, Idx> : std::tuple_element<Idx - std::tuple_size_v<Tuple1>, Tuple2> {};
        template <typename, typename, typename>
        struct concat_step;
        template <typename Tuple1, typename Tuple2, std::size_t... Idxs>
        struct concat_step<Tuple1, Tuple2, std::index_sequence<Idxs...>> {
            using type = std::tuple<typename concat_fetch<Tuple1, Tuple2, Idxs>::type...>;
        };
        template <typename, typename>
        struct concat_impl;
        template <typename Tuple, std::size_t... Idxs>
        struct concat_impl<Tuple, std::index_sequence<Idxs...>> {
            using type = std::tuple<std::tuple_element_t<Idxs, Tuple>...>;
        };
        template <typename...>
        struct concat;
        template <>
        struct concat<> { using type = std::tuple<>; };
        template <typename Tuple>
        struct concat<Tuple> : concat_impl<Tuple, std::make_index_sequence<std::tuple_size_v<Tuple>>> {};
        template <typename Tuple1, typename Tuple2, typename... Tuples>
        struct concat<Tuple1, Tuple2, Tuples...> : concat<
            typename concat_step<Tuple1, Tuple2,
                std::make_index_sequence<std::tuple_size_v<Tuple1> + std::tuple_size_v<Tuple2>>>::type,
            Tuples...> {};
    }
    /// @defgroup metaconcat utils::meta::concat
    /// @brief A [<i>TypeTrait</i>](Trait.html) that concatenates multiple `utils::tuple_like` types into a single `std::tuple` type.
    /// @{

    template <tuple_like... Tuples>
    struct concat : detail::concat<Tuples...> {};
    template <tuple_like... Tuples>
    using concat_t = concat<Tuples...>::type;
    /// @}

    namespace detail {
        template <typename Tuple, std::size_t>
        using repeat_limb = Tuple;
        template <typename Tuple, typename>
        struct repeat_impl;
        template <typename Tuple, std::size_t... Idxs>
        struct repeat_impl<Tuple, std::index_sequence<Idxs...>> : concat<repeat_limb<Tuple, Idxs>...> {};
    }
    /// @defgroup metarepeat utils::meta::repeat
    /// @brief A [<i>TypeTrait</i>(Trait.html) that forms a new `std::tuple` type
    /// by repeating the contents of a `utils::tuple_like` for `N` times.
    /// @{

    template <std::size_t N, tuple_like Tuple>
    struct repeat : detail::repeat_impl<Tuple, std::make_index_sequence<N>> {};
    template <std::size_t N, tuple_like Tuple>
    using repeat_t = repeat<N, Tuple>::type;
    /// @}

    namespace detail {
        template <typename Tuple, std::size_t Begin, typename RelIdxSeq>
        struct slice;
        template <typename Tuple, std::size_t Begin, std::size_t... RelIdxs>
        struct slice<Tuple, Begin, std::index_sequence<RelIdxs...>> {
            using type = std::tuple<std::tuple_element_t<Begin + RelIdxs, Tuple>...>;
        };
    }
    /// @defgroup metaslice utils::meta::slice
    /// @brief A [<i>TypeTrait</i>](Trait.html) that extracts a slice from a `utils::tuple_like` type
    /// from index `Begin` to index `End` (exclusive).
    ///
    /// Both `Begin` and `End` can be negative indices, which are normalized relative to the tuple size.
    /// If `Begin >= End`, an empty tuple is returned.
    /// @{

    template <tuple_like Tuple, std::ptrdiff_t Begin = 0, std::ptrdiff_t End = std::tuple_size_v<Tuple>>
    struct slice {
    private:
        static constexpr std::size_t begin = actual_index_v<Tuple, Begin>, end = actual_index_v<Tuple, End>;
    public:
        using type = decltype([]() {
            if constexpr (begin < end) return detail::slice<Tuple, begin, std::make_index_sequence<end - begin>>{};
            else return std::type_identity<std::tuple<>>{};
        }())::type;
    };
    template <tuple_like Tuple, std::ptrdiff_t Begin = 0, std::ptrdiff_t End = std::tuple_size_v<Tuple>>
    using slice_t = slice<Tuple, Begin, End>::type;
    /// @}

    /// @defgroup metainsert utils::meta::insert
    /// @brief A [<i>TypeTrait</i>](Trait.html) that inserts a `utils::tuple_like` type `Inserted` into
    /// a `utils::tuple_like` type `Tuple` at index `Idx`.
    ///
    /// The index `Idx` can be negative, which is normalized relative to the tuple size.
    /// @{

    template <tuple_like Tuple, std::ptrdiff_t Idx, tuple_like Inserted>
    struct insert : concat<slice_t<Tuple, 0, Idx>, Inserted, slice_t<Tuple, Idx>> {};
    template <tuple_like Tuple, std::ptrdiff_t Idx, tuple_like Inserted>
    using insert_t = insert<Tuple, Idx, Inserted>::type;
    /// @}

    /// @defgroup metaerase utils::meta::erase
    /// @brief A [<i>TypeTrait</i>](Trait.html) that erases elements from
    /// a `utils::tuple_like` type `Tuple` in the range [`Begin`, `End`).
    ///
    /// Both `Begin` and `End` can be negative indices, which are normalized relative to the tuple size.
    /// @{

    template <tuple_like Tuple, std::ptrdiff_t Begin, std::ptrdiff_t End>
    struct erase : concat<slice_t<Tuple, 0, Begin>, slice_t<Tuple, End>> {};
    template <tuple_like Tuple, std::ptrdiff_t Begin, std::ptrdiff_t End>
    using erase_t = erase<Tuple, Begin, End>::type;
    /// @}

    /// @defgroup metareplace utils::meta::replace
    /// @brief A [<i>TypeTrait</i>](Trait.html) that replaces the element at index `Idx`
    /// in a `utils::tuple_like` type `Tuple` with type `T`.
    ///
    /// The index `Idx` can be negative, which is normalized relative to the tuple size.
    /// @{

    template <tuple_like Tuple, std::ptrdiff_t Idx, typename T>
    struct replace : concat<slice_t<Tuple, 0, Idx>, std::tuple<T>, slice_t<Tuple, Idx + 1>> {};
    template <tuple_like Tuple, std::ptrdiff_t Idx, typename T>
    using replace_t = replace<Tuple, Idx, T>::type;
    /// @}

    namespace detail {
        template <typename ErasedResult, typename = void>
        struct infer { using type = ErasedResult; };
        template <typename ErasedResult>
        struct infer<ErasedResult, std::void_t<typename ErasedResult::type>> { using type = ErasedResult::type; };
    }
    /// @defgroup metainfer utils::meta::infer
    /// @brief A [<i>TypeTrait</i>](Trait.html) that converts an `ErasedResult` to a `Result`.
    ///
    /// If `ErasedResult` has a `type` member, that is returned; otherwise, `ErasedResult` itself is returned.
    /// @{

    template <typename ErasedResult>
    struct infer : detail::infer<ErasedResult> {};
    template <typename ErasedResult>
    using infer_t = infer<ErasedResult>::type;
    /// @}

    namespace detail {
        template <std::size_t Idx, template<typename...> typename Trait, typename TuplesTuple>
        struct map_step;
        template <std::size_t Idx, template<typename...> typename Trait, typename... Tuples>
        struct map_step<Idx, Trait, std::tuple<Tuples...>> {
            using type = infer_t<Trait<std::tuple_element_t<Idx, Tuples>...>>;
        };
        template <template<typename...> typename Trait, typename TuplesTuple, typename IdxSeq>
        struct map;
        template <template<typename...> typename Trait, typename TuplesTuple, std::size_t... Idxs>
        struct map<Trait, TuplesTuple, std::index_sequence<Idxs...>> {
            using type = std::tuple<typename map_step<Idxs, Trait, TuplesTuple>::type...>;
        };
    }
    /// @defgroup metamap utils::meta::map
    /// @brief A [<i>TypeTrait</i>](Trait.html) that applies a `Trait` template to
    /// corresponding elements across one or more `utils::tuple_like` types.
    ///
    /// This creates a new `std::tuple` where each element is the `infer`red result of applying `Trait`
    /// to the corresponding elements from the input tuples.
    /// @{
    template <template<typename...> typename Trait, tuple_like Tuple, tuple_like... Tuples>
    struct map : detail::map<Trait, std::tuple<Tuple, Tuples...>, std::make_index_sequence<std::tuple_size_v<Tuple>>> {};
    template <template<typename...> typename Trait, tuple_like Tuple, tuple_like... Tuples>
    using map_t = map<Trait, Tuple, Tuples...>::type;
    /// @}

    /// @defgroup metareduce utils::meta::reduce
    /// @brief A [<i>MetaTrait</i>](Trait.html) that applies a `Trait` template to all elements of a `utils::tuple_like` type,
    /// producing a single [<i>Result</i>](Result.html).
    ///
    /// The result is either a [<i>TypeResult</i>](Result.html) or a [<i>ValueResult</i>](Result.html) depending on the trait.
    /// @{
    template <template<typename...> typename Trait, tuple_like T>
    struct reduce : reduce<Trait, make_tuple_t<T>> {};
    template <template<typename...> typename Trait, typename... Ts>
    struct reduce<Trait, std::tuple<Ts...>> : Trait<Ts...> {};
    template <template<typename...> typename Trait, tuple_like T>
    using reduce_t = reduce<Trait, T>::type;
    template <template<typename...> typename Trait, tuple_like T>
    constexpr auto reduce_v = reduce<Trait, T>::value;
    /// @}

    namespace detail {
        template <typename... Ts>
        struct cartesian_product_prod;
        template <typename, typename>
        struct cartesian_product_push_back;
        template <typename... Ts, typename T>
        struct cartesian_product_push_back<cartesian_product_prod<Ts...>, T> {
            using type = cartesian_product_prod<Ts..., T>;
        };
        template <typename T>
        struct cartesian_product_wrap { using type = cartesian_product_prod<T>; };
        template <typename... Ts>
        struct cartesian_product_wrap<cartesian_product_prod<Ts...>> { using type = cartesian_product_prod<Ts...>; };
        template <typename T>
        struct cartesian_product_unwrap { using type = T; };
        template <typename... Ts>
        struct cartesian_product_unwrap<cartesian_product_prod<Ts...>> { using type = std::tuple<Ts...>; };
        template <typename, typename, std::size_t, typename>
        struct cartesian_product_step;
        template <typename Tuple1, typename Tuple2, std::size_t FirstSize, std::size_t... Idxs>
        struct cartesian_product_step<Tuple1, Tuple2, FirstSize, std::index_sequence<Idxs...>> {
            using type = std::tuple<typename cartesian_product_push_back<
                typename cartesian_product_wrap<std::tuple_element_t<Idxs % FirstSize, Tuple1>>::type,
                std::tuple_element_t<Idxs / FirstSize, Tuple2>>::type...>;
        };
        template <typename...>
        struct cartesian_product_impl;
        template <>
        struct cartesian_product_impl<> { using type = std::tuple<>; };
        template <typename... Ts>
        struct cartesian_product_impl<std::tuple<Ts...>> {
            using type = std::tuple<typename cartesian_product_unwrap<Ts>::type...>;
        };
        template <typename Tuple1, typename Tuple2, typename... Tuples>
        struct cartesian_product_impl<Tuple1, Tuple2, Tuples...> : cartesian_product_impl<
            typename cartesian_product_step<Tuple1, Tuple2,
                std::tuple_size_v<Tuple1>,
                std::make_index_sequence<std::tuple_size_v<Tuple1> * std::tuple_size_v<Tuple2>>>::type, Tuples...> {};
    }
    /// @defgroup metacartesian_product utils::meta::cartesian_product
    /// @brief A [<i>TypeTrait</i>](Trait.html) that returns the cartesian product of a pack of `utils::tuple_like` types.
    ///
    /// Formally, suppose `Tuples` consists of types `T1`, ..., `TN`, in that order,
    /// representing respectively @f$(T_1[1], ..., T_1[S_1])@f$, ..., @f$(T_N[1], ..., T_N[S_N])@f$`,
    /// where @f$S_I@f$ is `std::tuple_size_v<TI>`.
    /// Then `utils::meta::cartesian_product<Tuples...>::type` gives an `std::tuple` representing the ordered list of types
    /// @f$((T_1[J_1], ..., T_N[J_N]))_{J_1\in[S_1],...,J_N\in[S_N])@f$,
    /// where @f$J_1@f$ is always iterated, @f$J_2@f$ is only iterated after @f$J_1@f$ has completed a cycle, and so on.
    /// @{

    template <tuple_like... Tuples>
    struct cartesian_product : detail::cartesian_product_impl<Tuples...> {};
    template <tuple_like... Tuples>
    using cartesian_product_t = cartesian_product<Tuples...>::type;
    /// @}

    /// @defgroup metasum utils::meta::sum
    /// @brief A [<i>ValueTrait</i>](Trait.html) that computes the sum of `value` members from `ValueResult` types.
    /// @{
    template <typename... ValueResults>
    struct sum : std::integral_constant<std::uintmax_t, (static_cast<std::uintmax_t>(ValueResults::value) + ...)> {};
    template <typename... ValueResults>
    constexpr auto sum_v = sum<ValueResults...>::value;
    /// @}

    /// @defgroup metaproduct utils::meta::product
    /// @brief A [<i>ValueTrait</i>](Trait.html) that computes the product of `value` members from `ValueResult` types.
    /// @{
    template <typename... ValueResults>
    struct product : std::integral_constant<std::uintmax_t, (static_cast<std::uintmax_t>(ValueResults::value) * ...)> {};
    template <typename... ValueResults>
    constexpr auto product_v = product<ValueResults...>::value;
    /// @}

    /// @defgroup metaextract utils::meta::extract
    /// @brief A [<i>TypeTrait</i>](Trait.html) and [<i>MetaTrait</i>](Trait.html) that
    /// extracts the template arguments from a template instance.
    /// @{

    /// @brief `utils::meta::extract<T>` is empty if `T` not in the form `Tmpl<Ts...>`,
    /// where `Tmpl` is a class template and `Ts...` is a theoretical pack of types.
    template <typename T>
    struct extract {};
    /// @brief Main instantiation.
    template <template<typename...> typename Tmpl, typename... Args>
    struct extract<Tmpl<Args...>> {
        /// @brief A tuple of its template arguments.
        using type = std::tuple<Args...>;
        /// @brief A [<i>Trait</i>](Trait.html) which rebinds `T` to template arguments.
        template <typename... Ts>
        struct trait { using type = Tmpl<Ts...>; };
    };
    template <typename T>
    using extract_t = extract<T>::type;
    /// @}

    /// @defgroup metarebind utils::meta::rebind
    /// @brief A [<i>TypeTrait</i>](Trait.html) that rebinds a template instance `T` to `Args`.
    ///
    /// If `T` is of the form `Tmpl<Ts...>`, where `Ts...` is a theoretical pack of types,
    /// and `Tmpl<Args...>` is well-formed, `rebind<T>::type` is `Tmpl<Args...>`.
    /// Otherwise, `rebind<T>` is empty.
    /// @{
    template <typename T, typename... Args>
    struct rebind : extract<T>::template trait<Args...>::type {};
    template <typename T, typename... Args>
    using rebind_t = rebind<T, Args...>::type;
    /// @}

    namespace detail {
        template <typename, template<typename...> typename>
        struct replace_template {};
        template <template<typename...> typename Tmpl1, typename... Args, template<typename...> typename Tmpl2>
        struct replace_template<Tmpl1<Args...>, Tmpl2> { using type = Tmpl2<Args...>; };
    }
    /// @defgroup metareplace_template utils::meta::replace_template
    /// @brief A [<i>TypeTrait</i>](Trait.html) that instantiates `Tmpl` with the parameters of an instance `T` of another template.
    ///
    /// If `T` is of the form `TTmpl<Ts...>`, where `Ts...` is a theoretical pack of types, and `Tmpl<Ts...>` is well-formed,
    /// `utils::meta::replace_template<T, Tmpl>::type` is `Tmpl<Ts...>`.
    /// Otherwise, it is an empty type.
    /// @{

    template <typename T, template<typename...> typename Tmpl>
    struct replace_template : detail::replace_template<T, Tmpl> {};
    template <typename T, template<typename...> typename Tmpl>
    using replace_template_t = replace_template<T, Tmpl>::type;
    /// @}

    /// @brief A [<i>MetaTrait</i>](Trait.html) that creates a trait which accepts any number of types and always returns `Result`.
    /// @tparam Result: [<i>Result</i>](Result.html)
    template <typename Result>
    struct always {
        template <typename...>
        struct trait : Result {};
    };

    /// @brief A [<i>MetaTrait</i>](Trait.html) that binds template arguments to the front of a `Trait` template.
    ///
    /// This creates a new template that accepts fewer arguments by pre-filling the first arguments.
    template <template<typename...> typename Trait, typename... Args>
    struct bind_front {
        template <typename... Ts>
        struct trait : Trait<Args..., Ts...> {};
    };

    /// @brief A [<i>MetaTrait</i>](Trait.html) that binds template arguments to the back of a `Trait` template.
    ///
    /// This creates a new template that accepts fewer arguments by pre-filling the last arguments.
    template <template<typename...> typename Trait, typename... Args>
    struct bind_back {
        template <typename... Ts>
        struct trait : Trait<Ts..., Args...> {};
    };

    /// @defgroup metasubset_of utils::meta::subset_of
    /// @brief A [<i>ValueTrait</i>](Trait.html) that checks if every type in `SmallTuple` is contained in `BigTuple`.
    /// @{
    template <tuple_like SmallTuple, tuple_like BigTuple>
    struct subset_of :
            reduce<std::conjunction, map_t<bind_front<contained_in_trait, BigTuple>::template trait, SmallTuple>> {};
    template <tuple_like SmallTuple, tuple_like BigTuple>
    constexpr bool subset_of_v = subset_of<SmallTuple, BigTuple>::value;
    /// @}

    /// @defgroup metastrict_subset_of utils::meta::strict_subset_of
    /// @brief A [<i>ValueTrait</i>](Trait.html) that checks if `SmallTuple` is a strict subset of `BigTuple`.
    /// @{
    template <tuple_like SmallTuple, tuple_like BigTuple>
    struct strict_subset_of : std::bool_constant<
                std::tuple_size_v<SmallTuple> < std::tuple_size_v<BigTuple> && subset_of<SmallTuple, BigTuple>::value> {};
    template <tuple_like SmallTuple, tuple_like BigTuple>
    constexpr bool strict_subset_of_v = strict_subset_of<SmallTuple, BigTuple>::value;
    /// @}

    /// @defgroup metato_value_results utils::meta::to_value_results
    /// @brief A [<i>TypeTrait</i>](Trait.html) that converts a pack of constexpr values into a tuple of `ValueResult` types.
    ///
    /// Each value is wrapped in a type with a `value` member.
    /// @{
    template <auto... Values>
    struct to_value_results {
        using type = std::tuple<typename to_value_results<Values>::type...>;
    };
    template <auto Value>
    struct to_value_results<Value> {
        struct type { static constexpr auto value = Value; };
    };
    template <auto... Values>
    using to_value_results_t = to_value_results<Values...>::type;
    /// @}

    namespace detail {
        template <std::ptrdiff_t Begin, std::ptrdiff_t Step, typename T>
        struct range;
        template <std::ptrdiff_t Begin, std::ptrdiff_t Step, std::ptrdiff_t... Idxs>
        struct range<Begin, Step, std::integer_sequence<std::ptrdiff_t, Idxs...>> :
                pack<to_value_results_t<Begin + Idxs * Step>...> {};
    }
    /// @defgroup metarange utils::meta::range
    /// @brief A [<i>TypeTrait</i>](Trait.html) that generates a tuple of `ValueResult` types representing an arithmetic sequence.
    ///
    /// This generates a sequence starting at `Begin`, incrementing by `Step`,
    /// until reaching `End` (exclusive). Returns a tuple of value results.
    /// @{
    template <std::ptrdiff_t End, std::ptrdiff_t Begin = 0, std::ptrdiff_t Step = 1>
    struct range : detail::range<Begin, Step,
                std::make_integer_sequence<std::ptrdiff_t, (End - Begin) / Step>> {};
    template <std::ptrdiff_t End, std::ptrdiff_t Begin = 0, std::ptrdiff_t Step = 1>
    using range_t = range<End, Begin, Step>::type;
    /// @}

    /// @brief A [<i>MetaTrait</i>](Trait.html) that composes type traits.
    ///
    /// Given [<i>TypeTrait</i>](Trait.html)s `Trait1`, ..., `TraitN`, for any list of types `T1`, ..., `TM`,
    /// `utils::composite<Trait1, ..., TraitN>::template trait<T1, ..., TM>` gives
    /// `TraitN<...Trait1<T1, ..., TM>::type>::type`, if the expression is well-formed.
    /// @{
    template <template<typename...> typename First, template<typename> typename... After>
    struct composite {
        template <typename... Ts>
        struct trait : composite<After...>::template trait<typename First<Ts...>::type> {};
    };
    template <template<typename...> typename First>
    struct composite<First> {
        template <typename... Ts>
        struct trait : First<Ts...> {};
    };
    /// @}

    /// @defgroup metatransform utils::meta::transform
    /// @brief Applies a function to each element of a tuple, returning a new tuple with the results.
    /// @param f A callable that accepts each element of the tuple.
    /// @param t A `utils::tuple_like` object to transform.
    /// @returns A tuple that represents the results of `f` applied to each element of `t`.
    ///
    /// The resulting tuple retains qualifiers and references of the result types of `f`.
    template <tuple_like Tuple>
    constexpr auto transform(const auto& f, Tuple&& t) {
        const auto expand_transform = [&f]<typename... Ts>(Ts&&... elems) {
            return std::tuple<decltype(f(std::forward<Ts>(elems)))...>(f(std::forward<Ts>(elems))...);
        };
        return std::apply(expand_transform, std::forward<Tuple>(t));
    }
}
