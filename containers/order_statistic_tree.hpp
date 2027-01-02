#pragma once
#include <utility>
#include <memory>
#include <climits>
#include <cstddef>
#include <iterator>
#include <ranges>
#include <algorithm>
#include <array>
#include <optional>
#include <tuple>
#include <functional>
#include <stdexcept>
#include <containers/type.hpp>
#include <containers/graph.hpp>
#include <memory.hpp>
#include <ranges.hpp>
#include <type.hpp>
#include <functional.hpp>
#include <meta.hpp>
#include <compare.hpp>
#include <utility.hpp>
#include <swap.hpp>

namespace utils {
    namespace detail::test {
        struct order_statistic_tree;
    }
    /// @brief A sequence container that supports logarithmic time access, (arbitrary) insertion and deletion.
    ///
    /// `utils::order_statistic_tree` is a sequence container implemented using [AVL trees](https://en.wikipedia.org/wiki/AVL_tree).
    /// It supports (arbitrary) access, insertion and deletion in @f$O(\log N)@f$ time, with @f$O(N)@f$ storage, in the worst-case.
    /// Another advantage with `utils::order_statistic_tree` is the stability of its iterators.
    /// That is, usual access and modification operations do not invalidate past iterators.
    /// However, the inferior time complexity and overhead caused by tree traversal means that
    /// `std::vector` is most likely still the better choice if
    /// insertion or deletion in the middle of a dynamic sequence is not required.
    ///
    /// `utils::order_statistic_tree` meets the requirements of <i>Container</i>, <i>AllocatorAwareContainer</i>,
    /// <i>SequenceContainer</i>, <i>ReversibleContainer</i> and [<i>Graph</i>](Graph.html),
    /// except that `begin()`, `cbegin()`, `front()`, `rend()`, and `crend()` take logarithmic time.
    /// The optional sequence operations `emplace_front()`, `emplace_back()`, `push_front()`, `push_back()`,
    /// `pop_front()`, `pop_back()`, `operator[]`, and `at()` also take logarithmic time.
    /// Its interface also draws heavily on that of `std::set` and `std::map`.
    /// However, `utils::order_statistic_tree` is not an <i>AssociativeContainer</i>:
    /// lookup is by rank rather than by a stored key, and there is no `value_comp` member function.
    ///
    /// <h3>Iterator Invalidation</h3>
    /// All iterators are preserved unless otherwise specified in the documentation of member functions.
    /// In general, only operations that eliminate an element, instead of rewiring to other elements or another tree,
    /// invalidate iterators to the element.
    ///
    /// A valid iterator is one that is inside [ `begin()`, `end()` ].
    /// The behavior is undefined if the program produces or attempts indirection through an invalid iterator.
    /// In particular, incrementing `end()` or decrementing `begin()` is undefined.
    /// Moreover, it is also undefined to pass an invalid iterator or an iterator that does not belong to `*this`
    /// to any member or helper function that expects an `iterator` or `const_iterator`.
    /// (To clarify, passing iterators from another `utils::order_statistic_tree` to specify a source range is well-defined.)
    ///
    /// <h3>[Exception Guarantees](ExceptionGuarantees.html)</h3>
    /// All member and helper functions of this class provide (at least) strong exception guarantees.
    /// However, if an exception is thrown during the destruction of any element the container currently holds,
    /// only the weak exception guarantee can be provided.
    ///
    /// <h3>Time Complexity</h3>
    /// The time complexities of container operations are specified in their respective documentation.
    /// Throughout the documentation for `utils::order_statistic_tree`,
    /// - @f$N@f$ denotes the `size()` of the current container after (in the case of constructors) or before (in all other cases)
    /// the operation;
    /// - @f$M@f$ denotes the size of the source range, and @f$K@f$ denotes `other.size()` where a second container is involved;
    /// - @f$R@f$ is @f$O(M)@f$ if the source range satisfies `std::ranges::random_access_range` and `std::ranges::sized_range`,
    /// and @f$O(M\log M)@f$ otherwise.
    ///
    /// Copy/move construction/assignment of a value or an `Allocator` is considered a unit operation.
    ///
    /// @ctad{utilsorder_statistic_treectad}
    /// @helper{utilsorder_statistic_treehelper}
    /// @tparam T: Type of values.
    /// @tparam Allocator: An <i>Allocator</i> of `T`.
    /// The container acquires/releases memory and constructs/destroys elements in that memory through `Allocator`.
    template <typename T, typename Allocator = std::allocator<T>>
    requires (
        erasable<T, Allocator> &&
        simple_allocator<Allocator> && std::is_same_v<typename Allocator::value_type, T>)
    class order_statistic_tree {
        using enum binary_tree_traverse_direction_type;
        friend detail::test::order_statistic_tree;
    public:
        using size_type = std::size_t;
        using difference_type = std::ptrdiff_t;
        using key_type = size_type;
        using value_type = T;
        using key_compare = std::less<key_type>;
        using allocator_type = Allocator;
        using allocator_traits = std::allocator_traits<Allocator>;
        using reference = value_type&;
        using const_reference = const value_type&;
        using pointer = allocator_traits::pointer;
        using const_pointer = allocator_traits::const_pointer;
    private:
        static constexpr int size_type_bits = sizeof(size_type) * CHAR_BIT - 2;
    public:
        /// @brief A tree node.
        class node {
        public:
            using allocator_type = order_statistic_tree::allocator_traits::template rebind_alloc<node>;
            using allocator_traits = std::allocator_traits<allocator_type>;
            using pointer = allocator_traits::pointer;
            using const_pointer = allocator_traits::const_pointer;

            /// @brief Pointer to parent of node.
            ///
            /// If the current node is the root, the value is unspecified.
            /// In other words, it may point to a destroyed node or even deallocated storage.
            pointer parent;
            /// @brief Pointer to left child of node.
            ///
            /// `nullptr` if the left subtree is empty.
            pointer left;
            /// @brief Pointer to right child of node.
            ///
            /// `nullptr` if the right subtree is empty.
            pointer right;
            /// @brief Number of nodes in the left subtree.
            size_type left_size : size_type_bits;
            /// @brief The balance factor of the node.
            ///
            /// The balance factor is defined as the height of the left subtree subtracted from the height of the right subtree.
            difference_type balance : 2;
            /// @brief Storage for the value represented by the node.
            alignas(T) std::byte value[sizeof(T)];
            
            /// @brief Constructs node using the given information. A `T` is not constructed in `value`.
            constexpr node(
                pointer parent = nullptr, pointer left = nullptr, pointer right = nullptr,
                size_type left_size = 0, difference_type balance = 0) noexcept :
                parent(parent), left(left), right(right), left_size(left_size), balance(balance) {}
            /// @brief Constructs node with indeterminate values.
            constexpr node(indeterminate_t) noexcept {}
            /// @brief The copy constructor copy-initializes all data members except `value`.
            constexpr node(const node& other) noexcept :
                parent(other.parent), left(other.left), right(other.right), left_size(other.left_size), balance(other.balance) {}
            /// @brief The copy assignment operator copies all data members except `value`.
            constexpr node& operator=(const node& other) noexcept {
                parent = other.parent;
                left = other.left;
                right = other.right;
                left_size = other.left_size;
                balance = other.balance;
                return *this;
            }
            /// @brief Returns a reference to the `value_type` stored in the node.
            ///
            /// The cv-qualification and value category of the returned reference follow that of the caller, i.e. `Self`.
            template <typename Self>
            constexpr auto&& get_value(this Self&& self) noexcept {
                return std::forward_like<Self>(*std::launder(reinterpret_cast<follow_t<Self, value_type*>>(self.value)));
            }
        };
        /// @brief Node handle for `utils::order_statistic_tree`.
        ///
        /// This class follows the node-handle interface of `std::set`.
        /// The stored element is accessed through `value()`.
        /// Consult the C++ standard for the corresponding `std::set` node handle.
        class node_type {
        public:
            using key_type = key_type;
            using value_type = value_type;
            using allocator_type = allocator_type;
        private:
            node::pointer nd_;
            std::optional<allocator_type> alloc_;

            constexpr node_type(node::pointer nd, const allocator_type& alloc)
            noexcept(std::is_nothrow_copy_constructible_v<allocator_type>) :
                nd_(nd), alloc_(alloc) {}
            friend order_statistic_tree;

            constexpr void make_empty() noexcept {
                nd_ = nullptr;
                alloc_ = std::nullopt;
            }
        public:
            constexpr node_type() noexcept = default;
            constexpr node_type(node_type&& other) noexcept :
                nd_(std::move(other.nd_)), alloc_(std::move(other.alloc_)) {
                other.make_empty();
            }
            constexpr node_type& operator=(node_type&& other) {
                if (nd_) {
                    typename node::allocator_type node_alloc(*alloc_);
                    allocator_traits::destroy(*alloc_, std::addressof(nd_->get_value()));
                    node::allocator_traits::destroy(node_alloc, std::to_address(nd_));
                    node::allocator_traits::deallocate(node_alloc, nd_, 1);
                }
                nd_ = other.nd_;
                if (allocator_traits::propagate_on_container_move_assignment::value) alloc_ = std::move(other.alloc_);
                other.make_empty();
                return *this;
            }
            constexpr ~node_type() {
                if (!nd_) return;
                typename node::allocator_type node_alloc(*alloc_);
                allocator_traits::destroy(*alloc_, std::addressof(nd_->get_value()));
                node::allocator_traits::destroy(node_alloc, std::to_address(nd_));
                node::allocator_traits::deallocate(node_alloc, nd_, 1);
            }
            constexpr bool empty() const noexcept { return nd_ == nullptr; }
            explicit operator bool() const noexcept { return nd_ != nullptr; }
            constexpr allocator_type get_allocator() const { return *alloc_; }
            constexpr value_type& value() const { return nd_->get_value(); }
            constexpr void swap(node_type& other)
            noexcept(allocator_traits::propagate_on_container_swap::value || allocator_traits::is_always_equal::value) {
                using std::swap;
                swap(nd_, other.nd_);
                if (allocator_traits::propagate_on_container_swap::value || !alloc_ || !other.alloc_) {
                    swap(alloc_, other.alloc_);
                }
            }
        };
        /// @brief Information about a tree node. Used in traversal.
        ///
        /// An instance of `node_info` is a pointer to the field storing a pointer to the specified node.
        /// If the node is the root, it points to the relevant field of the container;
        /// otherwise, it points to that of the node's parent.
        ///
        /// The behavior is undefined if a program modifies the underlying `node` in any way.
        using node_info = const node::pointer*;
    private:
        template <typename Base>
        class iterator_base {
        public:
            using base_type = Base;
            using difference_type = difference_type;
            using value_type = value_type;
            using pointer = follow_t<Base, T*>;
            using reference = follow_t<Base, T&>;
            using iterator_category = std::bidirectional_iterator_tag;
            using iterator_concept = std::bidirectional_iterator_tag;
        private:
            node::pointer nd_;

            constexpr void step(node::pointer node::*dir, node::pointer node::*opp_dir) noexcept {
                if (nd_->*dir) {
                    nd_ = nd_->*dir;
                    while (nd_->*opp_dir) nd_ = nd_->*opp_dir;
                } else {
                    typename node::pointer prev;
                    do {
                        prev = nd_;
                        nd_ = nd_->parent;
                    } while (nd_->*dir == prev);
                }
            }
        public:
            constexpr iterator_base() noexcept = default;
            explicit constexpr iterator_base(node::pointer node) noexcept : nd_(node) {}
            template <std::convertible_to<Base> P>
            constexpr iterator_base(iterator_base<P> it) noexcept : nd_(it.get()) {}

            constexpr node::pointer get() const noexcept { return nd_; }

            constexpr reference operator*() const noexcept { return nd_->get_value(); }
            constexpr pointer operator->() const noexcept { return std::addressof(nd_->get_value()); }
            constexpr bool operator==(const iterator_base&) const noexcept = default;

            constexpr iterator_base& operator++() noexcept {
                step(&node::right, &node::left);
                return *this;
            }
            constexpr iterator_base operator++(int) noexcept { iterator_base cp = *this; ++*this; return cp; }
            constexpr iterator_base& operator--() noexcept {
                step(&node::left, &node::right);
                return *this;
            }
            constexpr iterator_base operator--(int) noexcept { iterator_base cp = *this; --*this; return cp; }
        };
    public:
        /// @brief An `std::bidirectional_iterator` and <i>ConstexprIterator</i> to `value_type`.
        using iterator = iterator_base<order_statistic_tree&>;
        /// @brief An `std::bidirectional_iterator` and <i>ConstexprIterator</i> to `const value_type`.
        using const_iterator = iterator_base<const order_statistic_tree&>;
        using reverse_iterator = std::reverse_iterator<iterator>;
        using const_reverse_iterator = std::reverse_iterator<const_iterator>;
        using insert_return_type = insert_return_type<iterator, node_type>;
        using traverse_direction_type = binary_tree_traverse_direction_type;
        static constexpr std::array<std::size_t, 1> possible_degrees{2};

        /// @brief A `utils::graph_traverser` for `utils::order_statistic_tree` which goes down the tree until
        /// the node at the target rank is found.
        class rank_traverser {
        private:
            size_type target_, current_;
        public:
            /// @brief Constructs the `rank_traverser`.
            /// @param target: target rank
            explicit constexpr rank_traverser(size_type target) noexcept : target_(target), current_(0) {}
            /// @brief Returns the target rank.
            constexpr size_type target() const noexcept { return target_; }
            /// @brief Returns the rank of the highest-ranked node out of all visited nodes which are not ranked above `target()`.
            ///
            /// If such a node does not exist, `0` is returned.
            constexpr size_type current() const noexcept { return current_; }
            /// @brief Traversal function.
            constexpr traverse_direction_type operator()(const order_statistic_tree&, node_info info) noexcept {
                const node& nd = **info;
                current_ += nd.left_size;
                if (target_ == current_) return stop;
                else if (target_ < current_) {
                    current_ -= nd.left_size;
                    return left;
                } else {
                    current_ += 1;
                    return right;
                }
            }
        };
        /// @brief A `utils::graph_traverser` for `utils::order_statistic_tree` which finds the deepest node.
        /// @tparam TR: type of the auxiliary traverser used for tie-breaking
        /// @note The data member storing the auxiliary traverser is marked with `[[no_unique_address]]`.
        template <typename TR = constant<left>>
        class depth_traverser {
        private:
            [[no_unique_address]] TR aux_;
        public:
            /// @brief Constructor.
            ///
            /// Constructs the internal auxiliary traverser with `args...`.
            template <typename... Args>
            explicit constexpr depth_traverser(Args&&... args)
            noexcept(std::is_nothrow_constructible_v<TR, Args&&...>)
            requires (std::is_constructible_v<TR, Args&&...>) : aux_(std::forward<Args>(args)...) {}
            /// @brief Returns a reference to the auxiliary traverser.
            template <typename Self>
            constexpr auto&& auxiliary_traverser(this Self&& self) noexcept { return self.aux_; }
            /// @brief Traversal function.
            ///
            /// The traverser always chooses the subtree of the greater height at any node.
            /// If the two subtrees are of equal height, the auxiliary traverser is invoked for tie-breaking.
            /// The traverser never returns `stop`.
            template <typename Self>
            constexpr traverse_direction_type operator()(this Self&& self, const order_statistic_tree& base, node_info nd) noexcept {
                const difference_type balance = (*nd)->balance;
                if (balance > 0) return right;
                if (balance < 0) return left;
                return self.aux_(base, nd);
            }
        };
        /// @brief A `utils::graph_traverser` for `utils::order_statistic_tree` which goes down the tree
        /// until the sentinel is reached.
        struct max_traverser {
            /// @brief Traversal function.
            ///
            /// The traverser always goes right.
            constexpr traverse_direction_type operator()(const order_statistic_tree&, node_info) noexcept { return right; }
        };
        /// @brief A `utils::graph_traverser` for `utils::order_statistic_tree` which goes down the tree
        /// until the minimum element is reached.
        struct min_traverser {
            /// @brief Traversal function.
            ///
            /// The traverser always goes left.
            constexpr traverse_direction_type operator()(const order_statistic_tree&, node_info) noexcept { return left; }
        };
    private:
        [[no_unique_address]] Allocator alloc_;
        node::pointer root_, end_;
        size_type size_, height_; // including the sentinel node

        constexpr void reset() noexcept {
            root_ = end_;
            size_ = 1;
            height_ = 1;
        }
        template <typename... Args>
        constexpr node::pointer make_node(node::pointer parent, Args&&... args) {
            return make_node_with_hint(parent, parent, std::forward<Args>(args)...);
        }
        constexpr node::pointer make_indeterminate_node() {
            return make_node_with_hint(nullptr, indeterminate);
        }
        template <typename... Args>
        constexpr node::pointer make_node_with_hint(allocator_traits::const_void_pointer hint, Args&&... args) {
            typename node::allocator_type node_alloc(alloc_);
            const typename node::pointer child = node::allocator_traits::allocate(node_alloc, 1, hint);
            try {
                node::allocator_traits::construct(node_alloc, std::to_address(child), std::forward<Args>(args)...);
            } catch (...) {
                node::allocator_traits::deallocate(node_alloc, child, 1);
                throw;
            }
            return child;
        }
        static constexpr void destroy_node(Allocator& alloc, node::pointer nd, bool holds_value = true) {
            if (holds_value) allocator_traits::destroy(alloc, std::addressof(nd->get_value()));
            typename node::allocator_type node_alloc(alloc);
            node::allocator_traits::destroy(node_alloc, std::to_address(nd));
            node::allocator_traits::deallocate(node_alloc, nd, 1);
        }
        constexpr void destroy_node(node::pointer nd, bool holds_value = true) { destroy_node(alloc_, nd, holds_value); }
        // child must the only child of og or nullptr
        // does not update left_size or balance
        static constexpr void replace_node(node::pointer* og, node::pointer child) noexcept {
            if (child) child->parent = (*og)->parent;
            *og = child;
        }
        // child must be the only child of nd or nullptr
        // does not update left_size or balance
        static constexpr void replace_node(node::pointer* og, node::pointer* nd, node::pointer child) noexcept {
            const typename node::pointer extracted = *og;
            *og = *nd;
            replace_node(nd, child);
            **og = *extracted;
            if ((*og)->left) (*og)->left->parent = *og;
            if ((*og)->right) (*og)->right->parent = *og;
        }
        // nd nullable
        static constexpr void replace_node(node::pointer og, node::pointer nd, node::pointer& root) noexcept {
            (og == root ? root : og->parent->left == og ? og->parent->left : og->parent->right) = nd;
            if (!nd) return;
            *nd = *og;
            if (nd->left) nd->left->parent = nd;
            if (nd->right) nd->right->parent = nd;
        }
        template <bool End = false>
        static constexpr void make_leaf(node::pointer nd) noexcept {
            nd->left = nullptr;
            if constexpr (!End) nd->right = nullptr;
            nd->left_size = 0;
            nd->balance = 0;
        }
        template <typename NodePtr>
        static constexpr NodePtr* ptr_to(node::pointer nd, traverse_direction_type& dir, NodePtr& root) noexcept {
            if (nd == root) return std::addressof(root);
            if (nd->parent->left == nd) {
                dir = left;
                return std::addressof(nd->parent->left);
            } else {
                dir = right;
                return std::addressof(nd->parent->right);
            }
        }
        static constexpr node::pointer* ptr_to_right_spine(node::pointer nd, node::pointer& root) noexcept {
            return nd == root ? std::addressof(root) : std::addressof(nd->parent->right);
        }
        constexpr node::pointer* ptr_to_right_spine(node::pointer nd) noexcept { return ptr_to_right_spine(nd, root_); }
        constexpr void detach_sentinel() noexcept { *ptr_to_right_spine(end_) = end_->left; }

        template <bool Safe = false, typename Self, typename TR, typename S, typename R = std::remove_cvref_t<S>::result_type>
        constexpr R do_traverse(this Self&& self, TR&& traverser, S&& strategy, follow_t<Self, typename node::pointer&> nd) {
            const node_info info = std::addressof(nd);
            const node_info* const info_ptr = std::addressof(info);
            if (Safe) if (!nd) return strategy(self, info_ptr, nullptr, nullptr, nullptr);
            const traverse_direction_type dir = traverser(self, info);
            if (dir == stop) return strategy(self, info_ptr, std::addressof(dir), nullptr, nullptr);
            if constexpr (requires { strategy.prepare(self, info, dir); })
                strategy.prepare(self, info, dir);
            if (dir == left) {
                R left = self.template do_traverse<Safe>(traverser, strategy, nd->left);
                return strategy(self, info_ptr, std::addressof(dir), std::addressof(left), nullptr);
            }
            if (dir == right) {
                R right = self.template do_traverse<Safe>(traverser, strategy, nd->right);
                return strategy(self, info_ptr, std::addressof(dir), nullptr, std::addressof(right));
            }
            if (dir == both) {
                R left = self.template do_traverse<Safe>(traverser, strategy, nd->left);
                R right = self.template do_traverse<Safe>(traverser, strategy, nd->right);
                return strategy(self, info_ptr, std::addressof(dir), std::addressof(left), std::addressof(right));
            }
            std::unreachable();
        }
        template <bool Safe = false, typename Self, typename TR, typename S, typename R = std::remove_cvref_t<S>::result_type>
        constexpr R do_traverse_through(this Self&& self, TR&& traverser, S&& strategy,
            node::pointer nd, follow_t<Self, typename node::pointer&> root) {
            traverse_direction_type parent_dir;
            auto info = self.ptr_to(nd, parent_dir, root);
            const node_info* const info_ptr = std::addressof(info);
            typename node::pointer parent = nd->parent;
            R result = self.template do_traverse<Safe>(traverser, strategy, *info);
            while (info != std::addressof(root)) {
                const traverse_direction_type dir = parent_dir;
                info = self.ptr_to(parent, parent_dir, root);
                parent = parent->parent;
                switch (dir) {
                    case left: {
                        result = strategy(self, info_ptr, std::addressof(dir), std::addressof(result), nullptr);
                        break;
                    }
                    case right: {
                        result = strategy(self, info_ptr, std::addressof(dir), nullptr, std::addressof(result));
                        break;
                    }
                    default: std::unreachable();
                }
            }
            return result;
        }
        // strategy cannot depend on dir
        template <typename Self, typename S, typename R = std::remove_cvref_t<S>::result_type>
        constexpr R do_traverse_spine(this Self&& self, S&& strategy, std::type_identity_t<R> nd_result,
            node::pointer nd, follow_t<Self, typename node::pointer&> root, bool right = true) {
            if (nd == root) return nd_result;
            node_info info = std::addressof(nd);
            const node_info* const info_ptr = std::addressof(info);
            typename node::pointer parent;
            const auto next = [&]() -> R {
                return right
                    ? strategy(self, info_ptr, nullptr, nullptr, std::addressof(nd_result))
                    : strategy(self, info_ptr, nullptr, std::addressof(nd_result), nullptr);
            };
            while (true) {
                parent = (*info)->parent;
                if (parent == root) {
                    info = std::addressof(root);
                    return next();
                } else {
                    info = std::addressof(right ? parent->parent->right : parent->parent->left);
                    nd_result = next();
                }
            }
        }

        // t23 nullable
        static constexpr void simple_rotate(node::pointer &x, node::pointer &z, node::pointer &t23) noexcept {
            const typename node::pointer zc = z;
            z = t23;
            if (t23) t23->parent = x;
            t23 = x;
            x = zc;
            zc->parent = t23->parent;
            t23->parent = zc;
        }
        static constexpr difference_type simple_rotate_balance(node::pointer x, node::pointer z, difference_type dir) noexcept {
            switch (dir) {
                case 1: {
                    z->left_size += x->left_size + 1;
                    break;
                }
                case -1: {
                    x->left_size -= z->left_size + 1;
                    break;
                }
                default: std::unreachable();
            }
            if (z->balance == 0) {
                x->balance = 1 * dir;
                z->balance = -1 * dir;
                return 0;
            } else {
                x->balance = 0 * dir;
                z->balance = 0 * dir;
                return -1;
            }
        }
        // t2, t3 nullable
        static constexpr void double_rotate(
            node::pointer &x, node::pointer &z, node::pointer &y, node::pointer &t2, node::pointer &t3) noexcept {
            simple_rotate(z, y, t3);
            simple_rotate(x, z, t2);
        }
        static constexpr difference_type double_rotate_balance(node::pointer x, node::pointer z, node::pointer y,
            difference_type dir) noexcept {
            switch (dir) {
                case 1: {
                    z->left_size -= y->left_size + 1;
                    y->left_size += x->left_size + 1;
                    break;
                }
                case -1: {
                    x->left_size -= z->left_size + y->left_size + 2;
                    y->left_size += z->left_size + 1;
                    break;
                }
                default: std::unreachable();
            }
            if (y->balance == 0) {
                x->balance = 0 * dir;
                z->balance = 0 * dir;
            } else if (y->balance * dir > 0) {
                x->balance = -1 * dir;
                z->balance = 0 * dir;
            } else {
                x->balance = 0 * dir;
                z->balance = 1 * dir;
            }
            y->balance = 0;
            return -1;
        }
        // returns change in height compared to before rebalancing (after applying change)
        static constexpr difference_type rebalance(node::pointer& root, difference_type change) noexcept {
            const difference_type balance = root->balance + change;
            difference_type dh;
            switch (balance) {
                case 2: {
                    if (root->right->balance >= 0) {
                        dh = simple_rotate_balance(root, root->right, 1);
                        simple_rotate(root, root->right, root->right->left);
                    } else {
                        dh = double_rotate_balance(root, root->right, root->right->left, 1);
                        double_rotate(root, root->right, root->right->left,
                            root->right->left->left, root->right->left->right);
                    }
                    break;
                }
                case -2: {
                    if (root->left->balance <= 0) {
                        dh = simple_rotate_balance(root, root->left, -1);
                        simple_rotate(root, root->left, root->left->right);
                    } else {
                        dh = double_rotate_balance(root, root->left, root->left->right, -1);
                        double_rotate(root, root->left, root->left->right,
                            root->left->right->right, root->left->right->left);
                    }
                    break;
                }
                case 1:
                case 0:
                case -1: {
                    root->balance = balance;
                    dh = 0;
                    break;
                }
                default: std::unreachable();
            }
            return dh;
        }

        template <typename... Args>
        struct insert_traverser_base {
            [[no_unique_address]] std::tuple<Args...> args;
            allocator_traits::const_void_pointer hint;
            node::pointer inserted;

            template <bool MakeNode, bool Hint>
            constexpr void prepare(const order_statistic_tree& base, node::pointer nd) noexcept(!MakeNode) {
                if constexpr (MakeNode) {
                    auto& m_base = const_cast<order_statistic_tree&>(base);
                    inserted = Hint ? m_base.make_node_with_hint(hint, nd) : m_base.make_node(nd);
                    try {
                        std::apply([this, &m_base](Args&&... args) {
                            allocator_traits::construct(m_base.alloc_,
                                reinterpret_cast<T*>(inserted->value), std::forward<Args>(args)...);
                        }, std::move(args));
                    } catch (...) {
                        m_base.destroy_node(inserted, false);
                        throw;
                    }
                } else {
                    make_leaf(inserted);
                    inserted->parent = nd;
                }
            }
        };
        template <bool MakeNode, bool Hint, typename... Args>
        struct insert_traverser : insert_traverser_base<Args...> {
            constexpr traverse_direction_type operator()(const order_statistic_tree& base, node_info info) noexcept(!MakeNode) {
                const typename node::pointer nd = *info;
                if (nd->right) return right;
                this->template prepare<MakeNode, Hint>(base, nd);
                nd->right = this->inserted;
                nd->balance += 1;
                return stop;
            }
            static constexpr auto transition =
            []<typename TRS, typename TSS, std::size_t Idx = meta::search_v<TRS, insert_traverser>>
            (graph_traverser_composition<TRS, TSS>& trc, const order_statistic_tree& base,
                node_info info, traverse_direction_type dir) noexcept(!MakeNode) -> traverse_direction_type {
                if (dir != stop) return dir;
                const typename node::pointer nd = *info;
                if (nd->left) {
                    trc.transition_to(Idx);
                    return left;
                }
                insert_traverser_base<Args...>& self = get<Idx>(trc).first;
                self.template prepare<MakeNode, Hint>(base, nd);
                nd->left = self.inserted;
                nd->left_size = 1;
                nd->balance -= 1;
                return stop;
            };
        };
        template <bool MakeNode, bool Hint, typename... Args>
        struct insert_front_traverser : insert_traverser_base<Args...> {
            constexpr traverse_direction_type operator()(const order_statistic_tree& base, node_info info) noexcept(!MakeNode) {
                const typename node::pointer nd = *info;
                if (nd->left) return left;
                this->template prepare<MakeNode, Hint>(base, nd);
                nd->left = this->inserted;
                nd->left_size = 1;
                nd->balance -= 1;
                return stop;
            }
        };
        template <bool MakeNode, bool Hint, typename... Args>
        struct insert_back_traverser : insert_traverser_base<Args...> {
            constexpr traverse_direction_type operator()(const order_statistic_tree& base, node_info info) noexcept(!MakeNode) {
                const typename node::pointer nd = *info;
                if (nd->right) return right;
                this->template prepare<MakeNode, Hint>(base, nd);
                nd->right = this->inserted;
                nd->balance += 1;
                return stop;
            }
        };
        struct extract_traverser_base {
            node::pointer extracted;
            node::pointer replacement;

            // child must be only child of nd or nullptr
            constexpr void replace_with(node::pointer* nd, node::pointer child) noexcept {
                this->replacement = *nd;
                replace_node(nd, child);
            }
            constexpr void extract(node::pointer& root) const noexcept {
                replace_node(extracted, replacement, root);
            }
        };
        struct extract_traverser : extract_traverser_base {
            constexpr traverse_direction_type operator()(const order_statistic_tree&, node_info info) noexcept {
                if ((*info)->right) return right;
                this->replace_with(const_cast<node::pointer*>(info), (*info)->left);
                return stop;
            }
            static constexpr auto transition =
            []<typename TRS, typename TSS, std::size_t Idx = meta::search_v<TRS, extract_traverser>>
            (graph_traverser_composition<TRS, TSS>& trc,
                const order_statistic_tree&, node_info info, traverse_direction_type dir) noexcept -> traverse_direction_type {
                if (dir != stop) return dir;
                extract_traverser_base& self = get<Idx>(trc).first;
                self.extracted = *info;
                if ((*info)->left) {
                    trc.transition_to(Idx);
                    return left;
                }
                self.replace_with(std::addressof((*info)->right), nullptr);
                (*info)->balance = 0;
                return stop;
            };
        };
        struct extract_front_traverser : extract_traverser_base {
            constexpr traverse_direction_type operator()(const order_statistic_tree&, node_info info) noexcept {
                if ((*info)->left) {
                    return left;
                }
                this->extracted = *info;
                this->replace_with(std::addressof((*info)->right), nullptr);
                (*info)->balance = 0;
                return stop;
            }
        };
        struct size_strategy {
            using result_type = size_type;

            template <typename D, typename L, typename R>
            static constexpr result_type operator()(const order_statistic_tree&, const node_info* info, D, L left, R right) noexcept {
                return (std::is_null_pointer_v<D> ? 0 : (**info)->left_size + 1) +
                    (std::is_null_pointer_v<L> ? 0 : *static_cast<result_type*>(left)) +
                    (std::is_null_pointer_v<R> ? 0 : *static_cast<result_type*>(right));
            }
        };
        struct height_strategy {
            using result_type = size_type;

            template <typename D, typename L, typename R>
            static constexpr result_type operator()(const order_statistic_tree&, const node_info*, D, L left, R right) noexcept {
                return !std::is_null_pointer_v<D> + std::max(
                    std::is_null_pointer_v<L> ? 0 : *static_cast<result_type*>(left),
                    std::is_null_pointer_v<R> ? 0 : *static_cast<result_type*>(right));
            }
        };
        struct find_strategy {
            using result_type = node::pointer;

            template <typename D, typename L, typename R>
            static constexpr result_type operator()(const order_statistic_tree& base,
                const node_info* info, D, L left, R right) noexcept {
                if constexpr (std::is_null_pointer_v<L> && std::is_null_pointer_v<R>)
                    return std::is_null_pointer_v<D> ? base.end_ : **info;
                else if constexpr (std::is_null_pointer_v<R>) return *left;
                else if constexpr (std::is_null_pointer_v<L>) return *right;
                else throw std::domain_error("'both' not supported by find_strategy");
            }
        };
        // Delta = 1 or -1
        template <difference_type Delta>
        struct rebalance_strategy {
            using result_type = difference_type;

            const difference_type dz = Delta; // change in size

            template <typename D, typename L, typename R>
            constexpr result_type operator()(const order_statistic_tree&, const node_info* info, D, L left, R right) const noexcept {
                typename node::pointer& nd = *const_cast<node::pointer*>(*info);
                if constexpr (std::is_null_pointer_v<L> && std::is_null_pointer_v<R>) {
                    if constexpr (Delta > 0) return nd->balance == 0 ? 0 : Delta;
                    else return Delta;
                } else if constexpr (std::is_null_pointer_v<R>) {
                    nd->left_size += dz;
                    const difference_type dh = Delta == 1
                        ? (nd->balance <= 0 ? *left : 0)
                        : (nd->balance < 0 ? *left : 0);
                    return dh + rebalance(nd, -*left);
                } else if constexpr (std::is_null_pointer_v<L>) {
                    const difference_type dh = Delta == 1
                        ? (nd->balance >= 0 ? *right : 0)
                        : (nd->balance > 0 ? *right : 0);
                    return dh + rebalance(nd, *right);
                } else {
                    throw std::domain_error("'both' not supported by rebalance_strategy");
                }
            }
        };
        using insert_strategy = rebalance_strategy<1>;
        using extract_strategy = rebalance_strategy<-1>;
        struct split_strategy {
            struct result_type {
                node::pointer pivot, left, right;
                size_type height, left_size, left_height, right_height;
            };

            template <typename D, typename L, typename R>
            static constexpr result_type operator()(const order_statistic_tree& base,
                const node_info* info, D, L left, R right) noexcept {
                typename node::pointer nd = **info;
                if constexpr (std::is_null_pointer_v<L> && std::is_null_pointer_v<R>) {
                    const size_type lh = base.do_height(nd->left);
                    const size_type rh = lh + nd->balance;
                    const size_type h = std::max(lh, rh) + 1;
                    return {nd, nd->left, nd->right, h, nd->left_size, lh, rh};
                } else if constexpr (std::is_null_pointer_v<R>) {
                    auto& [pivot, l, r, h, lz, lh, rh] = *left;
                    const size_type rth = h + nd->balance;
                    h = std::max(h, rth) + 1;
                    const auto [r_new, dh] = base.do_join(nd, r, nd->right, rth - rh);
                    r = r_new;
                    rh = std::max(rh, rth) + dh;
                    return *left;
                } else if constexpr (std::is_null_pointer_v<L>) {
                    auto& [pivot, l, r, h, lz, lh, rh] = *right;
                    const size_type lth = h - nd->balance;
                    h = std::max(lth, h) + 1;
                    lz += nd->left_size + 1;
                    const auto [l_new, dh] = base.do_join(nd, nd->left, l, lh - lth);
                    l = l_new;
                    lh = std::max(lth, lh) + dh;
                    return *right;
                } else {
                    throw std::domain_error("'both' not supported by split_strategy");
                }
            }
        };

        struct build_result {
            node::pointer root, min, max;
            size_type size, height;
        };
        // ctor(slot, rank(slot))
        // return {min_node, max_node, height}
        constexpr auto do_build(size_type begin, size_type end, node::pointer parent, node::pointer& slot, auto&& ctor)
        -> std::tuple<typename node::pointer, typename node::pointer, size_type> {
            if (begin >= end) return {parent, parent, 0};
            const size_type mid = (begin + end) / 2;
            slot = make_node(parent);
            try {
                ctor(reinterpret_cast<T*>(slot->value), mid);
            } catch (...) {
                destroy_node(slot, false);
                slot = nullptr;
                throw;
            }
            try {
                const auto [lmin, lmax, lh] = do_build(begin, mid, slot, slot->left, ctor);
                const auto [rmin, rmax, rh] = do_build(mid + 1, end, slot, slot->right, ctor);
                slot->left_size = mid - begin;
                slot->balance = rh - lh;
                return {lmin, rmax, std::max(lh, rh) + 1};
            } catch (...) {
                do_clear(slot);
                slot = nullptr;
                throw;
            }
        }
        template <typename F>
        constexpr build_result build(size_type size, F&& ctor) {
            typename node::pointer root = nullptr;
            const auto [min, max, h] = do_build(0, size, nullptr, root, std::forward<F>(ctor));
            return {root, min, max, size, h};
        }
        constexpr build_result build_from_random_access_range(auto begin, size_type size) {
            return build(size, [this, begin = std::move(begin)](T* storage, size_type rank) {
                allocator_traits::construct(alloc_, storage, begin[rank]);
            });
        }
        template <typename R>
        constexpr build_result build_from_range(R&& values) {
            if constexpr (ranges::random_access_range<R> && ranges::sized_range<R>) {
                return build_from_random_access_range(ranges::begin(values), ranges::size(values));
            } else {
                auto it = ranges::begin(values);
                auto end = ranges::end(values);
                if (it == end) return {nullptr, nullptr, nullptr, 0, 0};
                const typename node::pointer min = make_node(nullptr);
                try {
                    allocator_traits::construct(alloc_, reinterpret_cast<T*>(min->value), *it);
                } catch (...) {
                    destroy_node(min, false);
                    throw;
                }
                typename node::pointer root = min, max = min;
                size_type size = 1, h = 1;
                try {
                    while (++it != end) {
                        const typename node::pointer new_max = make_node(max);
                        try {
                            allocator_traits::construct(alloc_, reinterpret_cast<T*>(new_max->value), *it);
                        } catch (...) {
                            destroy_node(new_max, false);
                            throw;
                        }
                        max->right = new_max;
                        max->balance += 1;
                        h += do_traverse_spine(insert_strategy(), !max->left, max, root);
                        ++size;
                        max = new_max;
                    }
                } catch (...) {
                    do_clear(root);
                    throw;
                }
                return {root, min, max, size, h};
            }
        }
        constexpr build_result build_from_other(node::pointer root, auto&& ctor, node::pointer parent = nullptr) {
            if (!root) return {nullptr, parent, parent, 0, 0};
            const typename node::pointer m = make_node(parent, nullptr, nullptr, +root->left_size, +root->balance);
            try {
                allocator_traits::construct(alloc_, reinterpret_cast<T*>(m->value), ctor(root->get_value()));
            } catch (...) {
                destroy_node(m, false);
                throw;
            }
            try {
                const auto [l, lmin, lmax, lz, lh] = build_from_other(root->left, ctor, m);
                m->left = l;
                const auto [r, rmin, rmax, rz, rh] = build_from_other(root->right, ctor, m);
                m->right = r;
                return {m, lmin, rmax, lz + rz + 1, std::max(lh, rh) + 1};
            } catch (...) {
                do_clear(m);
                throw;
            }
        }
        constexpr void construct_from_build(const build_result& result) {
            try {
                const typename node::pointer end = make_node(result.max);
                root_ = result.root;
                end_ = end;
                if (root_) {
                    result.max->right = end_;
                    result.max->balance += 1;
                    size_ = result.size + 1;
                    height_ = result.height + do_traverse_spine(insert_strategy(), !result.max->left, result.max, root_);;
                } else {
                    reset();
                }
            } catch (...) {
                do_clear(result.root);
                throw;
            }
        }
        template <typename Cast>
        constexpr void do_assign(const order_statistic_tree& other, Cast&& cast, Allocator* og_alloc = nullptr) {
            typename node::pointer root, end;
            if (og_alloc) {
                end = make_indeterminate_node();
                end->right = nullptr;
            } else {
                end = end_;
            }
            try {
                if (other.root_ == other.end_) {
                    typename node::pointer left;
                    if (other.end_->left) {
                        left = make_node(end);
                        try {
                            allocator_traits::construct(alloc_, reinterpret_cast<T*>(left->value), cast(other.end_->left->get_value()));
                        } catch (...) {
                            destroy_node(left, false);
                            throw;
                        }
                    } else {
                        left = nullptr;
                    }
                    detach_sentinel();
                    root = end;
                    end->parent = nullptr;
                    end->left = left;
                } else {
                    bool left;
                    build_result result;
                    {
                        left = static_cast<bool>(other.end_->parent->right = other.end_->left);
                        const guard other_guard([&] { other.end_->parent->right = other.end_; });
                        result = build_from_other(other.root_, std::forward<Cast>(cast));
                    }
                    detach_sentinel();
                    root = result.root;
                    if (left) {
                        end->parent = result.max->parent; result.max->parent->right = end;
                        end->left = result.max; result.max->parent = end;
                    } else {
                        end->parent = result.max; result.max->right = end;
                        end->left = nullptr;
                    }
                }
            } catch (...) {
                if (og_alloc) destroy_node(end, false);
                throw;
            }
            end->left_size = other.end_->left_size;
            end->balance = other.end_->balance;
            size_ = other.size_;
            height_ = other.height_;
            const guard assign_guard([&] {
                root_ = root;
                end_ = end;
            });
            if (og_alloc) destroy_node(*og_alloc, end_, false);
            do_clear(og_alloc ? *og_alloc : alloc_, root_);
        }
        constexpr size_type do_size(node::pointer nd) const noexcept {
            return do_traverse<true>(max_traverser(), size_strategy(), std::as_const(nd));
        }
        constexpr size_type do_height(node::pointer nd) const noexcept {
            return do_traverse<true>(depth_traverser(), height_strategy(), std::as_const(nd));
        }
        template <bool Safe = true>
        constexpr node::pointer do_find(size_type rank) const noexcept {
            return do_traverse<Safe>(rank_traverser(rank), find_strategy(), root_);
        }
        static constexpr void do_clear(Allocator& alloc, node::pointer root) {
            if (!root) return;
            do_clear(alloc, root->left);
            do_clear(alloc, root->right);
            destroy_node(alloc, root);
        }
        constexpr void do_clear(node::pointer root) { do_clear(alloc_, root); }
        // left and right nullable
        // balance = height(right) - height(left)
        // returns the root of the joined tree and dh, where height(joined) = max(height(left), height(right)) + dh
        constexpr auto do_join(node::pointer pivot, node::pointer left, node::pointer right, difference_type balance) const noexcept
        -> std::pair<typename node::pointer, difference_type> {
            using dir_ptr = node::pointer node::*;
            typename node::pointer joined, consumed;
            dir_ptr lp, rp;
            difference_type dir;
            if (balance >= 0) {
                joined = right;
                consumed = left;
                lp = &node::left;
                rp = &node::right;
                dir = 1;
            } else {
                joined = left;
                consumed = right;
                lp = &node::right;
                rp = &node::left;
                dir = -1;
            }
            typename node::pointer* nd = std::addressof(joined);
            typename node::pointer parent = nullptr;
            while (balance * dir > 1) {
                balance += ((*nd)->balance * dir <= 0 ? -1 : -2) * dir;
                parent = *nd;
                nd = std::addressof((*nd)->*lp);
            }
            pivot->parent = parent;
            pivot->*lp = consumed; if (consumed) consumed->parent = pivot;
            pivot->*rp = *nd; if (*nd) (*nd)->parent = pivot;
            pivot->left_size = do_size(pivot->left);
            pivot->balance = balance;
            *nd = pivot;
            return {
                joined,
                do_traverse_spine(insert_strategy(do_size(consumed) + 1), 1, pivot, joined, dir == -1)
            };
        }
        constexpr void do_swap(order_statistic_tree& other) noexcept {
            using std::swap;
            swap(root_, other.root_);
            swap(end_, other.end_);
            swap(size_, other.size_);
            swap(height_, other.height_);
        }
        struct extract_result {
            node::pointer extracted;
            difference_type dh;
        };
        constexpr extract_result do_extract() noexcept {
            typename node::pointer& div = end_->left ? end_->left : *ptr_to_right_spine(end_->parent);
            graph_traverser_composition tr(
                fp::make_tuple(constant<stop>(), extract_traverser()),
                fp::make_tuple(extract_traverser::transition, identity_transition()));
            difference_type dh = do_traverse(tr, extract_strategy(), div);
            dh = do_traverse_spine(extract_strategy(), dh, div, root_);
            const extract_traverser& etr = get<1>(tr).first;
            etr.extract(root_);
            return {etr.extracted, dh};
        }
        constexpr extract_result do_extract(size_type rank, node::pointer& root) const noexcept {
            graph_traverser_composition tr(
                fp::make_tuple(rank_traverser(rank), extract_traverser()),
                fp::make_tuple(extract_traverser::transition, identity_transition()));
            const difference_type dh = do_traverse(tr, extract_strategy(), root);
            const extract_traverser& etr = get<1>(tr).first;
            etr.extract(root);
            return {etr.extracted, dh};
        }
        constexpr extract_result do_extract(node::pointer pos, node::pointer& root) const noexcept {
            graph_traverser_composition tr(
                fp::make_tuple(constant<stop>(), extract_traverser()),
                fp::make_tuple(extract_traverser::transition, identity_transition()));
            const difference_type dh = do_traverse_through(tr, extract_strategy(), pos, root);
            const extract_traverser& etr = get<1>(tr).first;
            etr.extract(root);
            return {etr.extracted, dh};
        }
        // returns change in height
        constexpr difference_type extract_max(node::pointer max, node::pointer& root) const noexcept {
            if (max == root) {
                root = max->left;
                return -1;
            }
            replace_node(std::addressof(max->parent->right), max->left);
            return do_traverse_spine(extract_strategy(), -1, max, root);
        }
        // returns change in height
        constexpr difference_type insert_max(node::pointer max, node::pointer& root) const noexcept {
            if (root) {
                return do_traverse(insert_back_traverser<false, false>({.inserted = max}), insert_strategy(), root);
            } else {
                root = max;
                make_leaf(max);
                return 1;
            }
        }

        constexpr order_statistic_tree(node::pointer root, node::pointer end, size_type size, size_type height, const Allocator& alloc)
        noexcept(std::is_nothrow_copy_constructible_v<Allocator>) :
            alloc_(alloc), root_(root), end_(end), size_(size), height_(height) { root_->parent = nullptr; }
        template <typename F>
        constexpr void do_build_construct(const order_statistic_tree& other, F&& cast) {
            if (other.root_ == other.end_) {
                end_ = make_node(nullptr);
                reset();
            } else {
                other.end_->parent->right = other.end_->left;
                const guard other_guard([&other] { other.end_->parent->right = other.end_; });
                const build_result result = build_from_other(other.root_, std::forward<F>(cast));
                try {
                    result.max->right = make_node(result.max);
                    root_ = result.root;
                    end_ = result.max->right;
                    size_ = other.size_;
                    height_ = other.height_;
                } catch (...) {
                    do_clear(result.root);
                    throw;
                }
            }
        }
        constexpr void do_move_construct(order_statistic_tree&& other) {
            const typename node::pointer end = other.make_node(nullptr);
            root_ = other.root_;
            end_ = other.end_;
            size_ = other.size_;
            height_ = other.height_;
            other.root_ = other.end_ = end;
            other.size_ = 1;
            other.height_ = 1;
        }
    public:
        /// @defgroup order_statistic_treeconstructors utils::order_statistic_tree::order_statistic_tree
        /// @brief Constructors.
        ///
        /// In the overloads below, if an `alloc` parameter is present, the allocator in the subject `utils::order_statistic_tree`
        /// is copy-constructed from it:
        ///
        /// (1),(2): Constructs an empty container.\n
        /// (3),(4): Constructs a container which consists of `n` copy-constructed/default-constructed `T`s.\n
        /// (5)-(7): Constructs a container whose values are constructed from the provided range in order.\n
        /// (8),(9): Copy constructor. Values in the new container are copy-constructed from that in `other`.
        /// If `alloc` is not provided, the allocator is obtained by calling
        /// `allocator_traits::select_on_container_copy_construction(other.get_allocator())`.\n
        /// (10),(11): Move constructor.
        /// If `alloc` is not provided, the allocator is move-constructed from that of `other` as well.
        /// If `get_allocator() == other.get_allocator()` after the construction of the stored allocator,
        /// ownership of iterators of `other`, including `other.end()`, is transferred to the new container.
        /// Otherwise, values in the new container are move-constructed from that in `other`,
        /// and ownership of iterators of `other` is unaffected.
        /// Regardless, `other` is left in a valid but unspecified state.
        ///
        /// <h3>Time Complexity</h3>
        /// (1),(2),(10): @f$O(1)@f$.\n
        /// (11): @f$O(1)@f$ if the allocators compare equal, and @f$O(K)@f$ otherwise.\n
        /// (3),(4),(8),(9): @f$O(N)@f$.\n
        /// (5)-(7): @f$O(R)@f$.
        /// @{
        // (1)
        constexpr order_statistic_tree() : order_statistic_tree(Allocator()) {}
        // (2)
        explicit constexpr order_statistic_tree(const Allocator& alloc) :
            alloc_(alloc), root_(make_node(nullptr)), end_(root_), size_(1), height_(1) {}
        // (3)
        constexpr order_statistic_tree(size_type n, const T& value, const Allocator& alloc = Allocator())
        requires (copy_insertable_into<order_statistic_tree>) : alloc_(alloc) {
            construct_from_build(build(n, [this, &value](T* storage, size_type) {
                allocator_traits::construct(alloc_, storage, value);
            }));
        }
        // (4)
        constexpr order_statistic_tree(size_type n, const Allocator& alloc = Allocator())
        requires (default_insertable_into<order_statistic_tree>) : alloc_(alloc) {
            construct_from_build(build(n, [this](T* storage, size_type) {
                allocator_traits::construct(alloc_, storage);
            }));
        }
        // (5)
        template <typename It, typename Sent>
        requires (
            std::input_iterator<It> &&
            emplace_constructible_into<order_statistic_tree, std::iter_reference_t<It>> &&
            std::sentinel_for<Sent, It>)
        constexpr order_statistic_tree(It begin, Sent end, const Allocator& alloc = Allocator()) :
            order_statistic_tree(std::from_range, ranges::subrange(std::move(begin), std::move(end)), alloc) {}
        // (6)
        constexpr order_statistic_tree(std::initializer_list<T> values, const Allocator& alloc = Allocator()) :
            order_statistic_tree(std::from_range, std::move(values), alloc) {}
        // (7)
        template <typename R>
        requires (
            ranges::input_range<R> &&
            emplace_constructible_into<order_statistic_tree, ranges::range_reference_t<R>>)
        constexpr order_statistic_tree(std::from_range_t, R&& values, const Allocator& alloc = Allocator()) : alloc_(alloc) {
            construct_from_build(build_from_range(std::forward<R>(values)));
        }
        // (8)
        constexpr order_statistic_tree(const order_statistic_tree& other)
        requires (copy_insertable_into<order_statistic_tree>) :
            order_statistic_tree(other, allocator_traits::select_on_container_copy_construction(other.get_allocator())) {}
        // (9)
        constexpr order_statistic_tree(const order_statistic_tree& other, const Allocator& alloc)
        requires (copy_insertable_into<order_statistic_tree>) : alloc_(alloc) {
            do_build_construct(other, cast<const T&>());
        }
        // (10)
        constexpr order_statistic_tree(order_statistic_tree&& other) : alloc_(std::move(other.alloc_)) {
            do_move_construct(std::move(other));
        }
        // (11)
        constexpr order_statistic_tree(order_statistic_tree&& other, const Allocator& alloc) : alloc_(alloc) {
            if (alloc_ == other.alloc_) {
                do_move_construct(std::move(other));
            } else {
                do_build_construct(other, cast<T&&>());
            }
        }
        /// @}
        /// @brief Destructor.
        ///
        /// Destroys the tree. The destructors of stored `T`s are called (in an unspecified order),
        /// before previously allocated storage is deallocated through the stored allocator.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(N)@f$.
        constexpr ~order_statistic_tree() {
            detach_sentinel();
            destroy_node(end_, false);
            do_clear(root_);
            std::destroy_at(std::addressof(alloc_));
            std::destroy_at(std::addressof(root_));
            std::destroy_at(std::addressof(end_));
        }
        /// @defgroup order_statistic_treeoperator= utils::order_statistic_tree::operator=
        /// @brief Assignment operators.
        /// 
        /// <h3>Iterator Invalidation</h3>
        /// All iterators to current elements are invalidated.
        /// For overloads (1) and (2), `end()` is also invalidated.
        /// 
        /// @returns `*this`.
        /// @{
        // (1)
        /// @brief The copy assignment operator replaces the contents with values copy-constructed from that in `other`.
        ///
        /// The result of the assignment is as if the following have been performed:
        /// 1. If `allocator_traits::propagate_on_container_copy_assignment::value` is true,
        /// assign the allocator with that in `other` using copy semantics.
        /// 2. Replace the contents with elements allocated using the new allocator, which hold values copy-constructed from `other`.
        /// 3. Destroy all values and deallocate all elements in the old contents using the old allocator.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(N+K)@f$.
        constexpr order_statistic_tree& operator=(const order_statistic_tree& other)
        requires (copy_insertable_into<order_statistic_tree>) {
            if constexpr (allocator_traits::propagate_on_container_copy_assignment::value) {
                Allocator old_alloc(alloc_);
                alloc_ = other.alloc_;
                try {
                    do_assign(other, cast<const T&>(), std::addressof(old_alloc));
                } catch (...) {
                    alloc_ = old_alloc;
                    throw;
                }
            } else {
                do_assign(other, cast<const T&>());
            }
            return *this;
        }
        // (2)
        /// @brief The move assignment operator replaces the contents with those of `other` using move semantics.
        ///
        /// The result of the assignment is as if the following have been performed:
        /// 1. If `allocator_traits::propagate_on_container_move_assignment::value` is true,
        /// assign the allocator with that in `other` using move semantics.
        /// 2. Otherwise, check if the new allocator is equal to the old one. If not,
        /// replace the contents with elements allocated using the new allocator,
        /// which hold values move-constructed from `other`.
        /// After that, proceed to Step 4.
        /// 3. Take ownership of the elements in `other`.
        /// 4. Destroy all values and deallocate all elements in the old contents using the old allocator.
        ///
        /// After the assignment, `other` is left in a valid but unspecified state.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(N)@f$ if the allocators compare equal or
        /// `allocator_traits::propagate_on_container_move_assignment::value` is true;
        /// otherwise @f$O(N+K)@f$.
        constexpr order_statistic_tree& operator=(order_statistic_tree&& other)
        noexcept(allocator_traits::is_always_equal::value)
        requires (
            allocator_traits::propagate_on_container_move_assignment::value ||
            allocator_traits::is_always_equal::value ||
            move_insertable_into<order_statistic_tree>) {
            using std::swap;
            if constexpr (allocator_traits::propagate_on_container_move_assignment::value) {
                clear();
                Allocator old_alloc = std::move(alloc_);
                alloc_ = std::move(other.alloc_);
                other.alloc_ = std::move(old_alloc);
                do_swap(other);
            } else if (alloc_ == other.alloc_) {
                clear();
                do_swap(other);
            } else {
                do_assign(std::move(other), cast<T&&>());
            }
            return *this;
        }
        // (3)
        /// @brief Replaces the contents with `values`.
        ///
        /// The values the container currently holds are destroyed, and all elements are deallocated.
        /// Then, `values` are inserted into the container in order.
        /// 
        /// <h3>Time Complexity</h3>
        /// @f$O(N+M)@f$.
        constexpr order_statistic_tree& operator=(std::initializer_list<T> values) {
            assign_range(std::move(values));
            return *this;
        }
        /// @}
        /// @defgroup order_statistic_treeassign utils::order_statistic_tree::assign, utils::order_statistic_tree::assign_range
        /// @brief Replaces the contents with a range of values.
        ///
        /// The values the container currently holds are destroyed, and all elements are deallocated.
        /// Values in the given range are then inserted into the container in order.
        /// 
        /// <h3>Iterator Invalidation</h3>
        /// All iterators to current elements, except `end()`, are invalidated.
        ///
        /// <h3>Time Complexity</h3>
        /// (1): @f$O(N+n)@f$.\n
        /// (2)-(4): @f$O(N+R)@f$.
        /// @{
        // (1)
        /// @brief Replaces the contents with `n` copies of `value`s.
        constexpr void assign(size_type n, const T& value)
        requires (copy_insertable_into<order_statistic_tree>) {
            assign_range(views::repeat(value, n));
        }
        // (2)
        /// @brief Replaces the contents with values in [ `begin`, `end` ).
        template <typename It, typename Sent>
        requires (
            std::input_iterator<It> &&
            emplace_constructible_into<order_statistic_tree, std::iter_reference_t<It>> &&
            std::sentinel_for<Sent, It>)
        constexpr void assign(It begin, Sent end) {
            assign_range(ranges::subrange(std::move(begin), std::move(end)));
        }
        // (3)
        /// @brief Replaces the contents with `values`.
        constexpr void assign(std::initializer_list<T> values)
        requires (copy_insertable_into<order_statistic_tree>) {
            assign_range(std::move(values));
        }
        // (4)
        /// @brief Replaces the contents with a range of `values`.
        template <typename R>
        requires (
            ranges::input_range<R> &&
            emplace_constructible_into<order_statistic_tree, ranges::range_reference_t<R>>)
        constexpr void assign_range(R&& values) {
            const build_result result = build_from_range(std::forward<R>(values));
            const guard assign_guard([this, &result] {
                make_leaf<true>(end_);
                end_->parent = result.max;
                if (result.root) {
                    result.max->right = end_;
                    result.max->balance += 1;
                    size_ = result.size + 1;
                    height_ = result.height + do_traverse_spine(insert_strategy(), !result.max->left, result.max, root_ = result.root);
                } else {
                    reset();
                }
            });
            detach_sentinel();
            do_clear(root_);
        }
        /// @}
        /// @brief Returns a copy of the stored allocator.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(1)@f$.
        constexpr allocator_type get_allocator() const noexcept { return alloc_; }
        /// @brief Returns the value at a given rank.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        /// @returns The value which has `rank` number of values before it.
        /// @throws std::out_of_range: if `rank >= size()`.
        template <typename Self>
        constexpr follow_t<Self, T&> at(this Self&& self, size_type rank) {
            if (const auto result = self.lookup(rank)) [[likely]] return *result;
            throw std::out_of_range("rank >= size()");
        }
        /// @brief Returns the value at a given rank.
        ///
        /// The behavior is undefined if `rank >= size()`.
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        /// @returns The value which has `rank` number of values before it.
        template <typename Self>
        constexpr follow_t<Self, T&> operator[](this Self&& self, size_type rank) noexcept {
            return self.do_traverse(rank_traverser(rank), find_strategy(), self.root_)->get_value();
        }
        /// @brief Returns an `std::optional` that refers to the value at the specified rank,
        /// or an `std::nullopt` if such a value does not exist.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        template <typename Self>
        constexpr std::optional<follow_t<Self, T&>> lookup(this Self&& self, size_type rank) noexcept {
            const typename node::pointer nd = self.do_find(rank);
            if (nd && nd != self.end_) [[likely]] return {nd->get_value()};
            else return std::nullopt;
        }
        /// @brief Returns a reference to the value stored in the first element of the container.
        ///
        /// The behavior is undefined if the container is empty.
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        template <typename Self>
        constexpr follow_t<Self, T&>& front(this Self&& self) noexcept { return *self.begin(); }
        /// @brief Returns a reference to the value stored in the last element of the container.
        ///
        /// The behavior is undefined if the container is empty.
        /// <h3>Time Complexity</h3>
        /// @f$O(1)@f$.
        template <typename Self>
        constexpr follow_t<Self, T&>& back(this Self&& self) noexcept {
            return self.end_->left ? self.end_->left->get_value() : self.end_->parent->get_value();
        }
        /// @defgroup order_statistic_treebegin utils::order_statistic_tree::begin, utils::order_statistic_tree::cbegin
        /// @brief Returns an iterator to the first element of the container.
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        /// @{

        template <typename Self>
        constexpr auto begin(this Self&& self) noexcept {
            typename node::pointer nd = self.root_;
            while (nd->left) nd = nd->left;
            return iterator_base<Self&>(nd);
        }
        constexpr const_iterator cbegin() const noexcept { return begin(); }
        /// @}
        /// @defgroup order_statistic_treeend utils::order_statistic_tree::end, utils::order_statistic_tree::cend
        /// @brief Returns an iterator to one past the last element of the container.
        ///
        /// The behavior is undefined if the iterator is dereferenced.
        /// <h3>Time Complexity</h3>
        /// @f$O(1)@f$.
        /// @{

        template <typename Self>
        constexpr auto end(this Self&& self) noexcept { return iterator_base<Self&&>(self.end_); }
        constexpr const_iterator cend() const noexcept { return end(); }
        /// @}
        /// @defgroup order_statistic_treerbegin utils::order_statistic_tree::rbegin, utils::order_statistic_tree::crbegin
        /// @brief Returns an iterator to the first element of the reverse range.
        ///
        /// The iterator points to the last element of the container.
        /// <h3>Time Complexity</h3>
        /// @f$O(1)@f$.
        /// @{

        template <typename Self>
        constexpr auto rbegin(this Self&& self) noexcept { return std::reverse_iterator(self.end()); }
        constexpr const_reverse_iterator crbegin() const noexcept { return rbegin(); }
        /// @}
        /// @defgroup order_statistic_treerend utils::order_statistic_tree::rend, utils::order_statistic_tree::crend
        /// @brief Returns an iterator to one past the last element of the reverse range.
        ///
        /// The returned iterator is `std::reverse_iterator(begin())`.
        /// The behavior is undefined if the iterator is dereferenced.
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        /// @{

        template <typename Self>
        constexpr auto rend(this Self&& self) noexcept { return std::reverse_iterator(self.begin()); }
        constexpr const_reverse_iterator crend() const noexcept { return rend(); }
        /// @}
        /// @brief Checks if the container has no elements.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(1)@f$.
        constexpr bool empty() const noexcept { return root_ == end_ && !root_->left; }
        /// @brief Returns the number of elements the container currently holds.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(1)@f$.
        constexpr size_type size() const noexcept {
            return size_ - 1; // minus one for sentinel
        }
        /// @brief Returns the theoretical maximum number of elements the container can hold.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(1)@f$.
        constexpr size_type max_size() const noexcept {
            typename node::allocator_type node_alloc(alloc_);
            return std::min<size_type>(
                node::allocator_traits::max_size(node_alloc), (size_type{1} << size_type_bits) - 1);
        }
        /// @brief Returns the height of the tree structure.
        ///
        /// Note that the tree structure always contains a sentinel node.
        /// Therefore, an empty container has height `1`.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(1)@f$.
        constexpr size_type height() const noexcept { return height_; }
        /// @brief Erases all elements currently held by the container.
        ///
        /// <h3>Iterator Invalidation</h3>
        /// All iterators to current elements, except `end()`, are invalidated.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(N)@f$.
        constexpr void clear() {
            const guard reset_guard([this] {
                make_leaf<true>(end_);
                reset();
            });
            detach_sentinel();
            do_clear(root_);
        }
    private:
        constexpr void do_insert(node::pointer nd) noexcept {
            nd->parent = end_->parent;
            nd->left = end_->left;
            nd->right = end_;
            nd->left_size = end_->left_size;
            nd->balance = end_->balance + 1;
            (end_ == root_ ? root_ : end_->parent->right) = nd;
            end_->parent = nd;
            make_leaf<true>(end_);
            if (nd->left) {
                nd->left->parent = nd;
                height_ += do_traverse_spine(insert_strategy(), 0, nd, root_);
            } else {
                height_ += do_traverse_spine(insert_strategy(), 1, nd, root_);
            }
            size_ += 1;
        }
        template <typename H, typename... Args>
        constexpr iterator do_emplace_back(H hint, Args&&... args) {
            typename node::pointer inserted = make_node_with_hint(std::is_null_pointer_v<H> ? end_ : hint);
            try {
                allocator_traits::construct(alloc_, reinterpret_cast<T*>(inserted->value), std::forward<Args>(args)...);
                do_insert(inserted);
                return iterator(inserted);
            } catch (...) {
                destroy_node(inserted, false);
                throw;
            }
        }
        template <typename H, typename... Args>
        constexpr iterator do_emplace_rank(H hint, size_type rank, Args&&... args) {
            using IT = insert_traverser<true, std::is_null_pointer_v<H>, Args&&...>;
            graph_traverser_composition tr(
                fp::make_tuple(rank_traverser(rank), IT({.args = std::tuple<Args&&...>(std::forward<Args>(args)...), .hint = hint})),
                fp::make_tuple(IT::transition, identity_transition()));
            height_ += do_traverse(tr, insert_strategy(), root_);
            size_ += 1;
            return iterator(get<1>(tr).first.inserted);
        }
        template <typename H, typename... Args>
        constexpr iterator do_emplace_before(H hint, const_iterator pos, Args&&... args) {
            using IT = insert_traverser<true, std::is_null_pointer_v<H>, Args&&...>;
            graph_traverser_composition tr(
                fp::make_tuple(constant<stop>(), IT({.args = std::tuple<Args&&...>(std::forward<Args>(args)...), .hint = hint})),
                fp::make_tuple(IT::transition, identity_transition()));
            height_ += do_traverse_through(tr, insert_strategy(), pos.get(), root_);
            size_ += 1;
            return iterator(get<1>(tr).first.inserted);
        }
        constexpr iterator do_insert_range(const build_result& build_result) noexcept {
            const auto& [r, rmin, rmax, rz, rh] = build_result;
            height_ += extract_max(end_, root_);
            difference_type dh;
            std::tie(root_, dh) = do_join(end_, root_, r, rh - height_);
            height_ = std::max(height_, rh) + dh;
            height_ += do_extract(end_, root_).dh;
            height_ += insert_max(end_, root_);
            size_ += rz;
            return rmin ? iterator(rmin) : end();
        }
        constexpr iterator do_insert_range(
            const split_strategy::result_type& split_result, const build_result& build_result) noexcept {
            const auto& [pivot, l, r, h, lz, lh, rh] = split_result;
            const auto& [m, mmin, mmax, mz, mh] = build_result;
            difference_type dh;
            std::tie(root_, dh) = do_join(pivot, m, r, rh - mh);
            height_ = std::max(mh, rh) + dh;
            height_ += extract_max(end_, root_);
            std::tie(root_, dh) = do_join(end_, l, root_, height_ - lh);
            height_ = std::max(lh, height_) + dh;
            height_ += do_extract(end_, root_).dh;
            height_ += insert_max(end_, root_);
            size_ += mz;
            return mmin ? iterator(mmin) : iterator(pivot);
        }
    public:
        /// @defgroup order_statistic_treeemplace utils::order_statistic_tree::emplace, utils::order_statistic_tree::emplace_hint
        /// @brief Constructs a new value in place and inserts it into the tree.
        ///
        /// For each `emplace` overload, a `emplace_hint` counterpart is provided which allows the caller to specify that
        /// the new element should be allocated as close to `hint` as possible.
        ///
        /// (1),(2): Inserts the constructed value at the back.
        /// (3),(4): Inserts the constructed value such that the new element has the specified `rank`.
        /// (5),(6): Inserts the constructed value before the given element.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        /// @returns An iterator to the newly constructed value.
        /// @{
        // (1)
        template <typename... Args>
        requires (
            !std::convertible_to<Args...[0]&&, size_type> && !std::convertible_to<Args...[0]&&, const_iterator> &&
            emplace_constructible_into<order_statistic_tree, Args&&...>)
        constexpr iterator emplace(Args&&... args) {
            return do_emplace_back(nullptr, std::forward<Args>(args)...);
        }
        // (2)
        template <typename... Args>
        requires (
            !std::convertible_to<Args...[0]&&, size_type> && !std::convertible_to<Args...[0]&&, const_iterator> &&
            emplace_constructible_into<order_statistic_tree, Args&&...>)
        constexpr iterator emplace_hint(const_iterator hint, Args&&... args) {
            return do_emplace_back(hint.get(), std::forward<Args>(args)...);
        }
        // (3)
        template <typename... Args>
        requires (emplace_constructible_into<order_statistic_tree, Args&&...>)
        constexpr iterator emplace(size_type rank, Args&&... args) {
            return do_emplace_rank(nullptr, rank, std::forward<Args>(args)...);
        }
        // (4)
        template <typename... Args>
        requires (emplace_constructible_into<order_statistic_tree, Args&&...>)
        constexpr iterator emplace_hint(const_iterator hint, size_type rank, Args&&... args) {
            return do_emplace_rank(hint.get(), rank, std::forward<Args>(args)...);
        }
        // (5)
        template <typename... Args>
        requires (emplace_constructible_into<order_statistic_tree, Args&&...>)
        constexpr iterator emplace(const_iterator pos, Args&&... args) {
            return do_emplace_before(nullptr, pos, std::forward<Args>(args)...);
        }
        // (6)
        template <typename... Args>
        requires (emplace_constructible_into<order_statistic_tree, Args&&...>)
        constexpr iterator emplace_hint(const_iterator hint, const_iterator pos, Args&&... args) {
            return do_emplace_before(hint.get(), pos, std::forward<Args>(args)...);
        }
        /// @}
        /// @brief Constructs a new value in place and inserts it at the front.
        ///
        /// The effects are equivalent to calling `*emplace(begin(), std::forward<Args>(args)...)`.
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        /// @returns A reference to the newly constructed value.
        template <typename... Args>
        requires (emplace_constructible_into<order_statistic_tree, Args&&...>)
        constexpr T& emplace_front(Args&&... args) {
            insert_front_traverser<true, false, Args&&...> tr({.args = std::tuple<Args&&...>(std::forward<Args>(args)...)});
            height_ += do_traverse(tr, insert_strategy(), root_);
            size_ += 1;
            return tr.inserted->get_value();
        }
        /// @brief Constructs a new value in place and inserts it at the back.
        ///
        /// The effects are equivalent to calling `*emplace(std::forward<Args>(args)...)`.
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        /// @returns A reference to the newly constructed value.
        template <typename... Args>
        requires (emplace_constructible_into<order_statistic_tree, Args&&...>)
        constexpr T& emplace_back(Args&&... args) {
            return *do_emplace_back(nullptr, std::forward<Args>(args)...);
        }
        /// @defgroup order_statistic_treeinsert utils::order_statistic_tree::insert, utils::order_statistic_tree::insert_range
        /// @brief Inserts value(s) into the container.
        ///
        /// Most overloads have three variants which, respectively, take
        /// 1. a value or a range of values,
        /// 2. a `rank` and a value or a range of values,
        /// 3. a `pos` and a value or a range of values.
        ///
        /// [1] inserts the given value(s) at the back, while [2] and [3] insert the given value(s) before the specified position.
        /// For [2], the behavior is undefined if `rank > size()`.
        /// Fill insertion has no back overload, because `insert(n, value)` would clash with `insert(rank, value)`.
        /// Use `append_range` with `std::views::repeat` instead.
        ///
        /// (1)-(3): Constructs a `T` from `value` before inserting it into the container.\n
        /// (4),(5): Inserts `n` values, each constructed from `value`.\n
        /// (6)-(8): For each `value` from `it` to `sent` in order,
        /// a `T` is constructed from `value` before it is inserted into the container.\n
        /// (9)-(11): Each `T` in `values` is inserted into the container in order.\n
        /// (12)-(14): Inserts the value owned by the provided node handle into the container.
        /// The behavior is undefined if `get_allocator() != nh.get_allocator()`.
        /// (15)-(17): For each `value` in `values` in order,
        /// a `T` is constructed from `value` before it is inserted into the container.
        ///
        /// <h3>Time Complexity</h3>
        /// (1)-(3),(12)-(14): @f$O(\log N)@f$.\n
        /// (4),(5): @f$O(n+\log(N+n))@f$.\n
        /// (6)-(11),(15)-(17): @f$O(R+\log(N+M))@f$.
        /// @returns An iterator to the first inserted element, or the element at the specified position if no elements are inserted.
        /// For (12), the returned struct contains such an iterator.
        /// @{
        // (1)
        template <typename P>
        requires (emplace_constructible_into<T, P&&>)
        constexpr iterator insert(P&& value) {
            return do_emplace_back(nullptr, std::forward<P>(value));
        }
        // (2)
        template <typename P>
        requires (emplace_constructible_into<T, P&&>)
        constexpr iterator insert(size_type rank, P&& value) {
            return do_emplace_rank(nullptr, rank, std::forward<P>(value));
        }
        // (3)
        template <typename P>
        requires (emplace_constructible_into<T, P&&>)
        constexpr iterator insert(const_iterator pos, P&& value) {
            return do_emplace_before(nullptr, pos, std::forward<P>(value));
        }
        // (4)
        template <typename P>
        requires (emplace_constructible_into<T, const P&>)
        constexpr iterator insert(size_type rank, size_type n, const P& value) {
            return insert_range(rank, views::repeat(value, n));
        }
        // (5)
        template <typename P>
        requires (emplace_constructible_into<T, const P&>)
        constexpr iterator insert(const_iterator pos, size_type n, const P& value) {
            return insert_range(pos, views::repeat(value, n));
        }
        // (6)
        template <typename It, typename Sent>
        requires (
            std::input_iterator<It> &&
            emplace_constructible_into<order_statistic_tree, std::iter_reference_t<It>> &&
            std::sentinel_for<Sent, It>)
        constexpr iterator insert(It begin, Sent end) {
            return insert_range(ranges::subrange(std::move(begin), std::move(end)));
        }
        // (7)
        template <typename It, typename Sent>
        requires (
            std::input_iterator<It> &&
            emplace_constructible_into<order_statistic_tree, std::iter_reference_t<It>> &&
            std::sentinel_for<Sent, It>)
        constexpr iterator insert(size_type rank, It begin, Sent end) {
            return insert_range(rank, ranges::subrange(std::move(begin), std::move(end)));
        }
        // (8)
        template <typename It, typename Sent>
        requires (
            std::input_iterator<It> &&
            emplace_constructible_into<order_statistic_tree, std::iter_reference_t<It>> &&
            std::sentinel_for<Sent, It>)
        constexpr iterator insert(const_iterator pos, It begin, Sent end) {
            return insert_range(pos, ranges::subrange(std::move(begin), std::move(end)));
        }
        // (9)
        constexpr iterator insert(std::initializer_list<T> values)
        requires (copy_insertable_into<order_statistic_tree>) {
            return insert_range(std::move(values));
        }
        // (10)
        constexpr iterator insert(size_type rank, std::initializer_list<T> values)
        requires (copy_insertable_into<order_statistic_tree>) {
            return insert_range(rank, std::move(values));
        }
        // (11)
        constexpr iterator insert(const_iterator pos, std::initializer_list<T> values)
        requires (copy_insertable_into<order_statistic_tree>) {
            return insert_range(pos, std::move(values));
        }
        // (12)
        constexpr insert_return_type insert(node_type&& nh) {
            const typename node::pointer nd = nh.nd_;
            if (nh.empty()) return {end()};
            do_insert(nd);
            nh.make_empty();
            return {iterator(nd), true};
        }
        // (13)
        constexpr iterator insert(size_type rank, node_type&& nh) {
            using IT = insert_traverser<false, false>;
            if (nh.empty()) return iterator(do_find<false>(rank));
            graph_traverser_composition tr(
                fp::make_tuple(rank_traverser(rank), IT({.inserted = nh.nd_})),
                fp::make_tuple(IT::transition, identity_transition()));
            height_ += do_traverse(tr, insert_strategy(), root_);
            size_ += 1;
            nh.make_empty();
            return iterator(get<1>(tr).first.inserted);
        }
        // (14)
        constexpr iterator insert(const_iterator pos, node_type&& nh) {
            using IT = insert_traverser<false, false>;
            if (nh.empty()) return iterator(pos.get());
            graph_traverser_composition tr(
                fp::make_tuple(constant<stop>(), IT({.inserted = nh.nd_})),
                fp::make_tuple(IT::transition, identity_transition()));
            height_ += do_traverse_through(tr, insert_strategy(), pos.get(), root_);
            size_ += 1;
            nh.make_empty();
            return iterator(get<1>(tr).first.inserted);
        }
        // (15)
        template <typename R>
        requires (
            ranges::input_range<R> &&
            emplace_constructible_into<order_statistic_tree, ranges::range_reference_t<R>>)
        constexpr iterator insert_range(R&& values) {
            return do_insert_range(build_from_range(std::forward<R>(values)));
        }
        // (16)
        template <typename R>
        requires (
            ranges::input_range<R> &&
            emplace_constructible_into<order_statistic_tree, ranges::range_reference_t<R>>)
        constexpr iterator insert_range(size_type rank, R&& values) {
            return do_insert_range(
                do_traverse(rank_traverser(rank), split_strategy(), root_),
                build_from_range(std::forward<R>(values)));
        }
        // (17)
        template <typename R>
        requires (
            ranges::input_range<R> &&
            emplace_constructible_into<order_statistic_tree, ranges::range_reference_t<R>>)
        constexpr iterator insert_range(const_iterator pos, R&& values) {
            return do_insert_range(
                do_traverse_through(constant<stop>(), split_strategy(), pos.get(), root_),
                build_from_range(std::forward<R>(values)));
        }
        /// @}
        /// @defgroup order_statistic_treepush_front utils::order_statistic_tree::push_front
        /// @brief Inserts `value` at the front of the container.
        ///
        /// The effects are equivalent to calling `insert(begin(), std::forward<decltype(value)>(value))`.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        /// @{

        constexpr void push_front(const T& value)
        requires (copy_insertable_into<order_statistic_tree>) { emplace_front(value); }
        constexpr void push_front(T&& value)
        requires (move_insertable_into<order_statistic_tree>) { emplace_front(std::move(value)); }
        /// @}
        /// @defgroup order_statistic_treepush_back utils::order_statistic_tree::push_back
        /// @brief Inserts `value` at the back of the container.
        ///
        /// The effects are equivalent to calling `insert(std::forward<decltype(value)>(value))`.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        /// @{

        constexpr void push_back(const T& value)
        requires (copy_insertable_into<order_statistic_tree>) { emplace_back(value); }
        constexpr void push_back(T&& value)
        requires (move_insertable_into<order_statistic_tree>) { emplace_back(std::move(value)); }
        /// @}
        /// @brief Inserts values in the given range at the front of the container in order.
        ///
        /// The effects are equivalent to calling `insert_range(begin(), std::forward<R>(values))`.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(R+\log(N+M))@f$.
        template <typename R>
        requires (
            ranges::input_range<R> &&
            emplace_constructible_into<order_statistic_tree, ranges::range_reference_t<R>>)
        constexpr void prepend_range(R&& values) {
            auto [l, lmin, lmax, lz, lh] = build_from_range(std::forward<R>(values));
            if (!l) return;
            lh += extract_max(lmax, l);
            difference_type dh;
            std::tie(root_, dh) = do_join(lmax, l, root_, height_ - lh);
            height_ = std::max(lh, height_) + dh;
            size_ += lz;
        }
        /// @brief Inserts values in the given range at the back of the container in order.
        ///
        /// The effects are equivalent to calling `insert_range(std::forward<R>(values))`.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(R+\log(N+M))@f$.
        template <typename R>
        constexpr void append_range(R&& values) { insert_range(std::forward<R>(values)); }
    private:
        constexpr void do_erase(const extract_result& result) {
            size_ -= 1;
            height_ += result.dh;
            destroy_node(result.extracted);
        }
        // first split at end, then split at begin
        constexpr iterator do_erase(const split_strategy::result_type& begin_result, const split_strategy::result_type& end_result) {
            difference_type dh;
            std::tie(root_, dh) =
                do_join(end_result.pivot, begin_result.left, end_result.right, end_result.right_height - begin_result.left_height);
            size_ -= end_result.left_size - begin_result.left_size;
            height_ = std::max(begin_result.left_height, end_result.right_height) + dh;
            destroy_node(begin_result.pivot);
            do_clear(begin_result.right);
            return iterator(end_result.pivot);
        }
    public:
        /// @defgroup order_statistic_treeerase utils::order_statistic_tree::erase
        /// @brief Removes the specified element(s) from the container.
        ///
        /// <h3>Iterator Invalidation</h3>
        /// Iterators to erased elements are invalidated.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(E+\log N)@f$, where @f$E@f$ is the number of elements removed.
        /// @returns An iterator to the element immediately succeeding the last removed element,
        /// or `end()` if the last element is removed.
        /// @{

        /// @brief Removes the last element of the container.
        ///
        /// The behavior is undefined if `empty()` is true.
        constexpr iterator erase() {
            do_erase(do_extract());
            return end();
        }
        /// @brief Removes the element at the specified `rank`.
        ///
        /// The behavior is undefined if `rank >= size()`.
        constexpr iterator erase(size_type rank) {
            do_erase(do_extract(rank, root_));
            return iterator(do_find<false>(rank));
        }
        /// @brief Removes the element at `pos`.
        ///
        /// The behavior is undefined if `pos == end()`.
        constexpr iterator erase(const_iterator pos) {
            iterator next(pos.get());
            ++next;
            do_erase(do_extract(pos.get(), root_));;
            return next;
        }
        /// @brief Removes the elements between the given ranks.
        ///
        /// Elements whose ranks belong to [ `begin`, `end` ) are erased.
        /// The behavior is undefined if `begin <= end && end <= size()` is not satisfied.
        constexpr iterator erase(size_type begin, size_type end) {
            if (begin == end) return do_find<false>(end);
            typename split_strategy::result_type
            end_result = do_traverse(rank_traverser(end), split_strategy(), root_),
            begin_result = do_traverse(rank_traverser(begin), split_strategy(), end_result.left);
            return do_erase(begin_result, end_result);
        }
        /// @brief Removes the elements inside the given range.
        /// 
        /// The behavior is undefined if [ `begin` , `end` ) is not a valid range in `*this`.
        constexpr iterator erase(const_iterator begin, const_iterator end) {
            if (begin == end) return iterator(end.get());
            typename split_strategy::result_type
            end_result = do_traverse_through(constant<stop>(), split_strategy(), end.get(), root_),
            begin_result = do_traverse_through(constant<stop>(), split_strategy(), begin.get(), end_result.left);
            return do_erase(begin_result, end_result);
        }
        /// @}
        /// @brief Removes the first element from the container.
        ///
        /// The effects are equivalent to calling `erase(begin())`.
        /// The behavior is undefined if `empty()` is true.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        constexpr void pop_front() {
            extract_front_traverser tr;
            height_ += do_traverse(tr, extract_strategy(), root_);
            tr.extract(root_);
            size_ -= 1;
            destroy_node(tr.extracted);
        }
        /// @brief Removes the last element from the container.
        ///
        /// The effects are equivalent to calling `erase()`.
        /// The behavior is undefined if `empty()` is true.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        constexpr void pop_back() { erase(); }
        /// @brief Exchange contents with another `utils::order_statistic_tree`.
        ///
        /// No copy, move and swap operations are performed on individual elements.
        /// The behavior is undefined if none of the following is satisfied:
        /// 1. `allocator_traits::propagate_on_container_swap::value` is `true`.
        /// 2. `get_allocator() == other.get_allocator()`.
        ///
        /// <h3>Iterator Invalidation</h3>
        /// Iterators to `*this` and `other` now belong to one another.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(1)@f$.
        constexpr void swap(order_statistic_tree& other) noexcept(allocator_traits::is_always_equal::value) {
            if constexpr (allocator_traits::propagate_on_container_swap::value) {
                using std::swap;
                swap(alloc_, other.alloc_);
            }
            do_swap(other);
        }
    private:
        constexpr node_type do_extract(const extract_result& result) noexcept {
            height_ += result.dh;
            size_ -= 1;
            return {result.extracted, alloc_};
        }
    public:
        /// @defgroup order_statistic_treeextract utils::order_statistic_tree::extract
        /// @brief Extract the specified element from the container without destruction or deallocation.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        /// @returns A `node_type` which owns the dangling element,
        /// which can be later inserted into another `utils::order_statistic_tree`.
        ///
        /// <h3>Iterator Invalidation</h3>
        /// Iterators to the extracted element are invalidated.
        ///
        /// @{

        /// @brief Extracts the last element of the container.
        ///
        /// The behavior is undefined if `empty()` is true.
        constexpr node_type extract() noexcept { return do_extract(do_extract()); }
        /// @brief Extracts the element at the specified `rank`.
        ///
        /// The behavior is undefined if `rank >= size()`.
        constexpr node_type extract(size_type rank) noexcept { return do_extract(do_extract(rank, root_)); }
        /// @brief Extracts the element at `pos`.
        ///
        /// The behavior is undefined if `pos == end()`.
        constexpr node_type extract(const_iterator pos) noexcept { return do_extract(do_extract(pos.get(), root_)); }
        /// @}
    private:
        constexpr order_statistic_tree do_split(const split_strategy::result_type& split_result) noexcept {
            const typename node::pointer end = end_;
            const size_type size = size_;
            root_ = split_result.left;
            end_ = split_result.pivot;
            allocator_traits::destroy(alloc_, std::addressof(end_->get_value()));
            height_ = split_result.left_height + insert_max(end_, root_);
            size_ = split_result.left_size + 1;
            return {split_result.right, end, size - size_, split_result.right_height, alloc_};
        }
        constexpr void do_merge(order_statistic_tree& other, const split_strategy::result_type& result) noexcept {
            difference_type dh;
            std::tie(root_, dh) = do_join(result.pivot, other.root_, result.right, result.right_height - other.height_);
            height_ = std::max(other.height_, result.right_height) + dh;
            height_ += do_extract(other.end_, root_).dh;
            std::tie(root_, dh) = do_join(other.end_, result.left, root_, height_ - result.left_height);
            height_ = std::max(result.left_height, height_) + dh;
            height_ += do_extract(other.end_, root_).dh;
            size_ += other.size();
            other.root_ = other.end_;
            make_leaf(other.end_);
            other.size_ = 1;
            other.height_ = 1;
        }
    public:
        /// @defgroup order_statistic_treesplit utils::order_statistic_tree::split
        /// @brief Split the container at a specified pivot.
        /// 
        /// Elements after the pivot are extracted from the current container to form a new `utils::order_statistic_tree`.
        /// The pivot value itself is destroyed during the process.
        /// 
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        /// @returns The new `utils::order_statistic_tree` formed from elements ranked after the pivot.
        ///
        /// <h3>Iterator Invalidation</h3>
        /// Iterator to the pivot becomes `end()`.
        /// Iterators to elements ranked after the pivot now belong to the returned `utils::order_statistic_tree`.
        /// @{
        
        /// @brief Splits the current container with the element at the specified `rank` as the pivot.
        /// 
        /// The behavior is undefined if `rank >= size()`.
        constexpr order_statistic_tree split(size_type rank)
        noexcept(std::is_nothrow_destructible_v<T> && std::is_nothrow_copy_constructible_v<Allocator>) {
            return do_split(do_traverse(rank_traverser(rank), split_strategy(), root_));
        }
        /// @brief Splits the current container with the element at `pos` as the pivot.
        /// 
        /// The behavior is undefined if `pos == end()`.
        constexpr order_statistic_tree split(const_iterator pos)
        noexcept(std::is_nothrow_destructible_v<T> && std::is_nothrow_copy_constructible_v<Allocator>) {
            return do_split(do_traverse_through(constant<stop>(), split_strategy(), pos.get(), root_));
        }
        /// @}
        /// @defgroup order_statistic_treemerge utils::order_statistic_tree::merge
        /// @brief Merges with another `utils::order_statistic_tree`.
        ///
        /// Transfers the elements of `other` to the current container at a specified position.
        /// The effects are equivalent to
        /// ```{c++}
        /// auto it = other.begin();
        /// while (it != other.end()) {
        ///     node_type nh = other.extract(it++);
        ///     if (/* overload (1) */) insert(std::move(nh));
        ///     if (/* overload (2) */) insert(rank, std::move(nh));
        ///     if (/* overload (3) */) insert(pos, std::move(nh));
        /// }
        /// ```
        /// For (1), `end()` and `other.end()` are also swapped.
        ///
        /// The behavior is undefined if `get_allocator() != other.get_allocator()`.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(\log(N+K))@f$.
        ///
        /// <h3>Iterator Invalidation</h3>
        /// The ownership of iterators to the elements of `other` is transferred to `*this`.
        /// For (1), the ownership of `end()` and `other.end()` is also swapped.
        /// @{
        // (1)
        /// @brief Merges with `other` at the back of the container.
        constexpr void merge(order_statistic_tree& other) noexcept {
            using std::swap;
            height_ += extract_max(end_, root_);
            [[assume(other.root_)]];
            difference_type dh;
            std::tie(root_, dh) = do_join(end_, root_, other.root_, other.height_ - height_);
            height_ = std::max(height_, other.height_) + dh;
            height_ += do_extract(end_, root_).dh;
            swap(end_, other.end_);
            size_ += other.size();
            other.root_ = other.end_;
            make_leaf(other.end_);
            other.size_ = 1;
            other.height_ = 1;
        }
        // (2)
        /// @brief Merges with `other` before the element at the specified `rank`.
        ///
        /// The behavior is undefined if `rank > size()`.
        constexpr void merge(size_type rank, order_statistic_tree& other) noexcept {
            do_merge(other, do_traverse(rank_traverser(rank), split_strategy(), root_));
        }
        // (3)
        /// @brief Merges with `other` before the element at `pos`.
        constexpr void merge(const_iterator pos, order_statistic_tree& other) noexcept {
            do_merge(other, do_traverse_through(constant<stop>(), split_strategy(), pos.get(), root_));
        }
        /// @}
        /// @brief Counts the number of elements at the specified rank.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(1)@f$.
        /// @returns `0` or `1` depending on if `rank` exists in the container.
        constexpr size_type count(size_type rank) const noexcept { return rank < size(); }
        /// @brief Returns an iterator to the element at the specified `rank`.
        ///
        /// If `rank >= size()`, `end()` is returned.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        template <typename Self>
        constexpr auto find(this Self&& self, size_type rank) noexcept {
            return iterator_base<Self&>(self.do_find(rank));
        }
        /// @brief Returns if `rank` exists in the container.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(1)@f$.
        constexpr bool contains(size_type rank) const noexcept { return rank < size(); }
        /// @brief Returns an iterator to the first element at the specified `rank`.
        ///
        /// If `rank >= size()`, `end()` is returned.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        template <typename Self>
        constexpr auto lower_bound(this Self&& self, size_type rank) noexcept {
            return self.find(rank);
        }
        /// @brief Returns an iterator to the first element ranked after `rank`.
        ///
        /// If `empty()` is true or `rank >= size() - 1`, `end()` is returned.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        template <typename Self>
        constexpr auto upper_bound(this Self&& self, size_type rank) noexcept {
            return rank < self.size() ? self.find(rank + 1) : self.end();
        }
        /// @brief Returns a pair of iterators bounding the range of elements at the specified `rank`.
        ///
        /// <h3>Time Complexity</h3>
        /// @f$O(\log N)@f$.
        /// @returns `{lower_bound(rank), upper_bound(rank)}`.
        template <typename Self>
        constexpr auto equal_range(this Self&& self, size_type rank) noexcept {
            return std::pair(self.lower_bound(rank), self.upper_bound(rank));
        }
        /// @brief Traverse the tree using `traverser`, and produce a value using `strategy`.
        ///
        /// (1) is provided to fulfill the [<i>Graph</i>](Graph.html) requirement.
        /// For (2), let @f$T@f$ be the traversal graph induced by `traverser` starting at `pos`,
        /// and @f$P@f$ be the (unique) path from the root to `pos`.
        /// The returned value is then recursively produced by `strategy` on the reverse of @f$T\cup P@f$,
        /// except that `strategy.prepare`, if available, is not called on @f$P@f$.
        /// In particular, the output of (1) is equivalent to that of
        /// `traverse(std::forward<TR>(traverser), std::forward<S>(strategy), root)`.
        ///
        /// The behavior is undefined if `pos == end()`.
        /// @{
        // (1)
        template <graph_traverser<order_statistic_tree> TR, graph_strategy<order_statistic_tree> S>
        constexpr std::remove_cvref_t<S>::result_type traverse(TR&& traverser, S&& strategy) const {
            return do_traverse<true>(std::forward<TR>(traverser), std::forward<S>(strategy), root_);
        }
        // (2)
        template <graph_traverser<order_statistic_tree> TR, graph_strategy<order_statistic_tree> S>
        constexpr std::remove_cvref_t<S>::result_type traverse(TR&& traverser, S&& strategy, const_iterator pos) const {
            return do_traverse_through<true>(
                std::forward<TR>(traverser), std::forward<S>(strategy), pos.get(), root_);
        }
        /// @}
        /// @brief Returns a functor for comparing ranks.
        /// @returns `key_compare()`.
        static constexpr key_compare key_comp() noexcept { return {}; }
    };
    /// @defgroup utilsorder_statistic_treectad Deduction Guides for utils::order_statistic_tree
    /// @{

    template <std::input_iterator It, std::sentinel_for<It> Sent, typename Allocator = std::allocator<std::iter_value_t<It>>>
    order_statistic_tree(It, Sent, Allocator = Allocator())
    -> order_statistic_tree<std::iter_value_t<It>, Allocator>;

    template <ranges::input_range R, typename Allocator = std::allocator<ranges::range_value_t<R>>>
    order_statistic_tree(std::from_range_t, R&&, Allocator = Allocator())
    -> order_statistic_tree<ranges::range_value_t<R>, Allocator>;
    /// @}
    /// @defgroup utilsorder_statistic_treehelper Helper Constructs for utils::order_statistic_tree
    /// @{

    /// @brief Checks if two `utils::order_statistic_tree`s have equal contents.
    ///
    /// `lhs` and `rhs` are equal if and only if they have the same number of values,
    /// and each pair of values compares equal in order.
    ///
    /// <h3>Time Complexity</h3>
    /// @f$O(1)@f$ if sizes differ, and @f$O(N)@f$ otherwise, where @f$N@f$ is the size of the larger container.
    template <std::equality_comparable T, typename Alloc>
    constexpr bool operator==(const order_statistic_tree<T, Alloc>& lhs, const order_statistic_tree<T, Alloc>& rhs) noexcept {
        if (lhs.size() != rhs.size()) return false;
        return ranges::equal(lhs, rhs);
    }
    /// @brief Compares the contents of two `utils::order_statistic_tree`s lexicographically.
    ///
    /// The return value is produced as if by
    /// `std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end(), synth_three_way)`.
    /// If none of the following is satisfied, the behavior is undefined:
    /// 1. `T` satisfies `std::three_way_comparable`.
    /// 2. `<` is defined for values of (possibly const-qualified) `T`, and induces a total ordering.
    ///
    /// <h3>Time Complexity</h3>
    /// @f$O(N)@f$, where @f$N@f$ is the size of the larger container.
    template <typename T, typename Alloc>
    constexpr synth_three_way_result_t<T> operator<=>(
        const order_statistic_tree<T, Alloc>& lhs, const order_statistic_tree<T, Alloc>& rhs) noexcept {
        return std::lexicographical_compare_three_way(
            lhs.begin(), lhs.end(), rhs.begin(), rhs.end(), synth_three_way);
    }
    /// @}
}