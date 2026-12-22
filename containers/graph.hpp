#pragma once
#include <type_traits>
#include <concepts>
#include <cstddef>
#include <span>
#include <optional>
#include <array>
#include <numeric>
#include <bitmask.hpp>
#include <type.hpp>
#include <meta.hpp>
#include <ranges.hpp>
#include <swap.hpp>

/**
 * @file
 * @brief Common interface for graph containers.
 */

namespace utils {
    /// @brief Denotes that the nodes of a [<i>Graph</i>](graph.html) have dynamic degrees,
    /// i.e. it is a <i>DynamicGraph</i>.
    inline constexpr struct dynamic_degree_t{} dynamic_degree;
    /// @brief Specifies that `T` is a traverser for `G`.
    ///
    /// Given the following values:
    /// | Value | Definition |
    /// | - | - |
    /// | `traverser` | a traverser of type `TR` |
    /// | `graph` | a const reference to the [<i>Graph</i>](graph.html) `traverser` is traversing |
    /// | `info` | a const reference to a `G::node_info` describing the node `traverser` is at |
    ///
    /// The following operation should be supported:
    /// | Expression | Semantics |
    /// | - | - |
    /// | `traverser(graph, info)` | Returns which child(ren) of the current node `traverser` should visit next. |
    ///
    /// It is also required that for any valid `graph`, the traverser induces a finite traversal over `graph`, starting at its root.
    template <typename TR, typename G>
    concept graph_traverser = requires (TR traverser, const G& graph, const typename G::node_info& info) {
        { traverser(graph, info) } -> std::same_as<typename G::traverse_direction_type>;
    };
    namespace detail {
        template <typename S, typename G, std::size_t Deg, typename... Args>
        struct is_fixed_graph_strategy_at : std::conjunction<
            is_fixed_graph_strategy_at<S, G, Deg - 1, Args..., std::nullptr_t>,
            is_fixed_graph_strategy_at<S, G, Deg - 1, Args..., typename std::remove_cvref_t<S>::result_type*>> {};
        template <typename S, typename G, typename... Args>
        struct is_fixed_graph_strategy_at<S, G, 0, Args...> : std::bool_constant<
            requires (S& strategy, const G& graph, const typename G::node_info* info, const typename G::traverse_direction_type dir) {
                { strategy(graph, info, std::addressof(dir), std::declval<Args>()...) }
                -> std::same_as<typename std::remove_cvref_t<S>::result_type>;
            }
        > {};

        template <typename S, typename G, std::size_t Deg, typename... Args>
        struct is_fixed_graph_strategy_nullable_at : is_fixed_graph_strategy_nullable_at<S, G, Deg - 1, Args..., std::nullptr_t> {};
        template <typename S, typename G, typename... Args>
        struct is_fixed_graph_strategy_nullable_at<S, G, 0, Args...> : std::bool_constant<
            requires (S& strategy, const G& graph, const typename G::node_info* info) {
                { strategy(graph, info, nullptr, std::declval<Args>()...) }
                -> std::same_as<typename std::remove_cvref_t<S>::result_type>;
            }
        > {};

        template <typename S, typename G, std::size_t DegBegin = 0, std::size_t DegEnd = G::possible_degrees.size()>
        struct is_fixed_graph_strategy : std::conjunction<
            is_fixed_graph_strategy_nullable_at<S, G, G::possible_degrees[DegBegin]>,
            is_fixed_graph_strategy_at<S, G, G::possible_degrees[DegBegin]>,
            is_fixed_graph_strategy<S, G, DegBegin + 1, DegEnd>> {};
        template <typename S, typename G, std::size_t DegEnd>
        struct is_fixed_graph_strategy<S, G, DegEnd, DegEnd> : std::true_type {};

        template <typename S, typename G, typename R = std::remove_cvref_t<S>::result_type, typename SS = std::span<std::optional<R>>>
        struct is_dynamic_graph_strategy : std::bool_constant<
            requires (S& strategy, const G& graph, const typename G::node_info* info, const typename G::traverse_direction_type dir) {
                { strategy(graph, info, nullptr, std::declval<SS>()) } -> std::same_as<R>;
                { strategy(graph, info, std::addressof(dir), std::declval<SS>()) } -> std::same_as<R>;
            }
        > {};

        template <typename S, typename G, typename = decltype(G::possible_degrees)>
        struct is_graph_strategy : is_fixed_graph_strategy<S, G> {};
        template <typename S, typename G>
        struct is_graph_strategy<S, G, const dynamic_degree_t> : is_dynamic_graph_strategy<S, G> {};
    }
    /// @brief Specifies that `S` is a strategy for traversing `G`.
    ///
    /// A graph strategy produces a value at every node (in `graph`) the traverser visits,
    /// which is "joined" in a bottom-up manner to produce a final output from the traversal.
    /// Suppose a traverser following `strategy` of type `S` is currently at a node $v$ with children $c_1,...,c_n$.
    /// Define the following types and values:
    /// <table>
    ///     <tr>
    ///         <th>Value</th>
    ///         <th>Definition</th>
    ///     </tr>
    ///     <tr>
    ///         <td><code>graph</code></td>
    ///         <td>a const reference to the [<i>Graph</i>](graph.html) <code>G</code> the traverser is traversing</td>
    ///     </tr>
    ///     <tr>
    ///         <td><code>info</code></td>
    ///         <td>
    ///             a pointer to a const <code>G::node_info</code> describing the node $v$,
    ///             or <code>nullptr</code> if $v$ does not exist
    ///         </td>
    ///     </tr>
    ///     <tr>
    ///         <td><code>dir</code></td>
    ///         <td>
    ///             a const reference to a <code>G::traverse_direction_type</code>
    ///             representing the direction decided by the traverser
    ///         </td>
    ///     </tr>
    ///     <tr>
    ///         <td><code>r_i</code></td>
    ///         <td>
    ///             a (non-const) pointer to the traversal result at child $c_i$ of $v$,
    ///             or a literal <code>nullptr</code> if $c_i$ is not visited
    ///         </td>
    ///     </tr>
    ///     <tr>
    ///         <td><code>results</code></td>
    ///         <td>
    ///             an <code>std::span</code> to a contiguous range of <code>std::optional$ltS::result_type$gt</code>
    ///             representing the traversal results at the children of $v$,
    ///             with children not visited corresponding to <code>std::nullopt</code>
    ///         </td>
    ///     </tr>
    /// </table>
    /// Note that the lifetime of the objects referenced by `info`, `dir`, `r_i` and `results` are only guaranteed to last
    /// the function calls to which they are passed.
    ///
    /// The following operation should then be supported:
    /// <table>
    /// <tr>
    ///     <th>Expression</th>
    ///     <th>Semantics</th>
    /// </tr>
    /// <tr>
    ///     <td><code>S::result_type</code></td>
    ///     <td>A <i>MoveConstructible</i> and <i>Destructible</i> object type that is the output from <code>strategy</code>.</td>
    /// </tr>
    /// <tr>
    ///     <td>
    ///         <code>strategy.prepare(graph, *info, dir)</code><br>
    ///         <span style="color:green">(optional)</span>
    ///     </td>
    ///     <td>
    ///         If well-formed, called once before any recursive call to <code>strategy</code>.
    ///         That is, this member function is called if and only if at least one child slot is selected for visitation,
    ///         regardless of whether the selected slot contains an existing node.
    ///     </td>
    /// </tr>
    /// <tr>
    ///     <td>
    ///         <code>strategy(graph, info, r_1, ..., r_n)</code><br>
    ///         <span style="color:green">(for <i>FixedGraph</i>s)</span>
    ///     </td>
    ///     <td rowspan="2">Returns the result at $v$ given the previous results at $v$'s children.</td>
    /// </tr>
    /// <tr>
    ///     <td>
    ///         <code>strategy(graph, info, results)</code><br>
    ///         <span style="color:green">(for <i>DynamicGraph</i>s)</span>
    ///     </td>
    /// </tr>
    /// </table>
    template <typename S, typename G>
    concept graph_strategy = (
        std::is_object_v<typename std::remove_cvref_t<S>::result_type> &&
        std::is_move_constructible_v<typename std::remove_cvref_t<S>::result_type> &&
        std::is_destructible_v<typename std::remove_cvref_t<S>::result_type> &&
        !std::is_array_v<typename std::remove_cvref_t<S>::result_type> &&
        !std::is_reference_v<typename std::remove_cvref_t<S>::result_type> &&
        detail::is_graph_strategy<S, G>::value);

    /// @group{binary_tree_traverse_direction_type}
    /// @brief A natural [<i>Graph</i>](graph.html) traverse direction type for binary trees.
    /// @{

    /// The underlying values are assigned such that a left (resp. right) turn is represented by the first (resp. second) bit,
    /// making it suitable as a bitmask.
    enum class binary_tree_traverse_direction_type {
        stop = 0b00, left = 0b01, right = 0b10, both = 0b11
    };
    /// @brief Bitmask operations are enabled on `utils::binary_tree_traverse_direction_type`.
    template <>
    inline constexpr bool enable_bitmask<binary_tree_traverse_direction_type> = true;
    /// @}

    namespace detail {
        template <typename TR, typename G>
        struct is_graph_traverser : std::bool_constant<graph_traverser<TR, G>> {};
        template <typename TS, typename TRC, typename G>
        struct is_transition : std::bool_constant<
            requires {
                { std::declval<TS&>()(std::declval<TRC&>(),
                    std::declval<const G&>(), std::declval<const typename G::node_info&>(),
                    std::declval<const typename G::traverse_direction_type&>()) }
                -> std::same_as<typename G::traverse_direction_type>;
            }
        > {};
    }
    /// @brief A finite state machine that composes multiple `utils::graph_traverser`s.
    ///
    /// A `utils::graph_traverser_composition` is constructed from a tuple (or a [<i>StructuralTupleLike</i>](TupleLike.html))
    /// of graph traversers and a matching tuple of transition closures.
    /// It maintains a state counter, which is an `std::size_t` which tracks the traverse it current acts as.
    /// The counter defaults to `0`, i.e. the first traverser in `TRS`.
    /// On each invocation, it forwards the function call to the current underlying traverser,
    /// then redirects the output to the corresponding transition closure, which decides state transition and transforms the output.
    /// (Of course, the closure can decide to stay at the current state or leave the output unchanged.)
    ///
    /// <h3>Time Complexity</h3>
    /// The time taken by each invocation of a `utils::graph_traverser_composition` is @f$O(1)@f$ plus
    /// that taken by the current underlying traverser.
    /// In particular, the running time is constant with respect to the number of states.
    /// This is possible via a jump table technique, one of which is constructed per [<i>Graph</i>](graph.html)
    /// the `utils::graph_traverser_composition` is invoked on.
    ///
    /// @helper{utilsgraph_traverser_compositionhelper}
    /// @ctad{utilsgraph_traverser_compositionctad}
    /// @tparam TRS: a [<i>StructuralTupleLike</i>](TupleLike.html) of underlying traversers
    /// @tparam TSS: a [<i>StructuralTupleLike</i>](TupleLike.html) of corresponding transition closures
    /// @see utils::identity_transition
    /// @{

    template <tuple_like TRS, tuple_like TSS>
    requires (std::tuple_size_v<TRS> == std::tuple_size_v<TSS>)
    class graph_traverser_composition {
    private:
        TRS traversers_;
        TSS transition_objs_;
        std::size_t state_ = 0;

        template <std::size_t State, typename G>
        struct transition {
            static constexpr auto run(graph_traverser_composition& trc, const G& graph, const G::node_info& info)
            -> G::traverse_direction_type {
                return get<State>(trc.transition_objs_)(trc, graph, info, get<State>(trc.traversers_)(graph, info));
            }
        };
        template <typename G>
        struct transition_table {
            static constexpr auto value = []() {
                using F = G::traverse_direction_type(graph_traverser_composition&, const G&, const typename G::node_info&);
                std::array<F*, std::tuple_size_v<TRS>> out;
                [&out]<std::size_t State = 0>(this auto&& self) {
                    if constexpr (State < std::tuple_size_v<TSS>) {
                        out[State] = &transition<State, G>::run;
                        if (State != std::tuple_size_v<TRS>) self.template operator()<State + 1>();
                    }
                }();
                return out;
            }();
        };
    public:
        /// @defgroup utilsgraph_traverser_composition utils::graph_traverser_composition::graph_traverser_composition
        /// @{

        /// @brief Default constructor.
        constexpr graph_traverser_composition() = default;
        /// @brief Forward constructs underlying traversers and transition closures.
        template <typename U, typename V>
        requires (std::is_constructible_v<TRS, U&&> && std::is_constructible_v<TSS, V&&>)
        constexpr graph_traverser_composition(U&& traversers, V&& transitions) :
            traversers_(std::forward<U>(traversers)), transition_objs_(std::forward<V>(transitions)) {}
        /// @}
        /// @brief Returns the index of the current underlying traverser.
        constexpr std::size_t current() const noexcept { return state_; }
        /// @brief Change the state counter to `state`.
        ///
        /// After the call, the new underlying traverser would be that at position `state` in `TRS`.
        constexpr void transition_to(std::size_t state) noexcept { state_ = state; }
        /// @brief Reset the state counter to its default state.
        ///
        /// After the call, the new underlying traverser is the first one in `TRS`.
        constexpr void reset() noexcept { state_ = 0; }
        /// @brief Traversal function.
        ///
        /// Let `S` be the current state counter,
        /// and `trs` and `tss` be the tuple of underlying traversers and transition closures, respectively.
        /// Then an invocation of `utils::traverser_composition` is equivalent to
        /// `get<S>(tss)(*this, get<S>(trs)(graph, info))`.
        template <typename G>
        requires (
            meta::reduce_v<std::conjunction,
                meta::map_t<meta::bind_back<detail::is_graph_traverser, G>::template trait, TRS>> &&
            meta::reduce_v<std::conjunction,
                meta::map_t<meta::bind_back<detail::is_transition, graph_traverser_composition, G>::template trait, TSS>>)
        constexpr G::traverse_direction_type operator()(const G& graph, const G::node_info& info) {
            return transition_table<G>::value[state_](*this, graph, info);
        }
        /// @defgroup utilsgraph_traverser_compositionswap utils::graph_traverser_composition::swap
        /// @brief Swaps underlying traversers and transition closures with another `utils::graph_traverser_composition`.
        /// @{

        constexpr void swap(graph_traverser_composition& other)
        noexcept (std::is_nothrow_swappable_v<TRS> && std::is_nothrow_swappable_v<TSS>)
        requires (std::is_swappable_v<TRS> && std::is_swappable_v<TSS>) {
            using std::swap;
            swap(traversers_, other.traversers_);
            swap(transition_objs_, other.transition_objs_);
        }
        constexpr void swap(const graph_traverser_composition& other)
        noexcept (std::is_nothrow_swappable_v<const TRS> && std::is_nothrow_swappable_v<const TSS>)
        requires (std::is_swappable_v<const TRS> && std::is_swappable_v<const TSS>) {
            using std::swap;
            swap(traversers_, other.traversers_);
            swap(transition_objs_, other.transition_objs_);
        }
        /// @}
        /// @defgroup getgraph_traverser_composition get(utils::graph_traverser_composition)
        /// @brief Returns a pair of references to the underlying traverser and transition closure at the given index.
        ///
        /// The const-qualification and value category of the returned references follow that of `trc`.
        /// @{

        template <std::size_t Idx>
        friend constexpr auto get(graph_traverser_composition& trc) noexcept
        -> std::pair<std::tuple_element_t<Idx, TRS>&, std::tuple_element_t<Idx, TSS>&> {
            return {get<Idx>(trc.traversers_), get<Idx>(trc.transition_objs_)};
        }
        template <std::size_t Idx>
        friend constexpr auto get(const graph_traverser_composition& trc) noexcept
        -> std::pair<const std::tuple_element_t<Idx, TRS>&, const std::tuple_element_t<Idx, TSS>&> {
            return {get<Idx>(trc.traversers_), get<Idx>(trc.transition_objs_)};
        }
        template <std::size_t Idx>
        friend constexpr auto get(graph_traverser_composition&& trc) noexcept
        -> std::pair<std::tuple_element_t<Idx, TRS>&&, std::tuple_element_t<Idx, TSS>&&> {
            return {get<Idx>(trc.traversers_), get<Idx>(trc.transition_objs_)};
        }
        template <std::size_t Idx>
        friend constexpr auto get(const graph_traverser_composition&& trc) noexcept
        -> std::pair<const std::tuple_element_t<Idx, TRS>&&, const std::tuple_element_t<Idx, TSS>&&> {
            return {get<Idx>(trc.traversers_), get<Idx>(trc.transition_objs_)};
        }
        /// @}
    };
}
namespace std {
    /// @defgroup utilsgraph_traverser_compositionhelper Helper Classes for utils::graph_traverser_composition
    /// @{

    /// @brief Provides the number of underlying traversers of a `utils::graph_traverser_composition`.
    template <typename TRS, typename TSS>
    struct tuple_size<utils::graph_traverser_composition<TRS, TSS>> :
        std::integral_constant<std::size_t, std::tuple_size_v<TRS>> {};
    /// @brief Provides the `std::pair` of underlying traverser and transition function at a given index.
    template <std::size_t Idx, typename TRS, typename TSS>
    struct tuple_element<Idx, utils::graph_traverser_composition<TRS, TSS>> {
        using type = std::pair<std::tuple_element_t<Idx, TRS>, std::tuple_element_t<Idx, TSS>>;
    };
    /// @}
}
namespace utils {
    /// @defgroup utilsgraph_traversercompositionctad Deduction Guides for utils::graph_traverser_composition
    /// @{
    template <typename TRS, typename TSS>
    graph_traverser_composition(TRS, TSS) -> graph_traverser_composition<TRS, TSS>;
    /// @}

    /// @brief A transition function for `utils::graph_traverser_composition` which acts like an identity function
    /// and does not change the current state.
    struct identity_transition {
        /// @brief The function call operator simply returns the given direction.
        template <typename TRS, typename TSS, typename G>
        static constexpr G::traverse_direction_type operator()(graph_traverser_composition<TRS, TSS>&,
            const G&, const G::node_info&, const G::traverse_direction_type& dir) { return dir; }
    };
}