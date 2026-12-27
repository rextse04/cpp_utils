#define BOOST_TEST_MODULE containers/allocators.hpp
#include <common.hpp>
#include <containers/allocators.hpp>
#include <containers/order_statistic_tree.hpp>
#include <memory>
#include <memory.hpp>
#include <string>
#include <type_traits>
#include <utility>

using namespace utils;
using namespace utils::test;

template <typename Alloc>
constexpr bool allocator_traits_round_trip() {
    using rebound = typename std::allocator_traits<Alloc>::template rebind_alloc<char>;
    using round_trip = typename std::allocator_traits<rebound>::template rebind_alloc<typename Alloc::value_type>;
    return std::is_same_v<round_trip, Alloc>;
}

template <typename Ptr>
void check_nullable_pointer() {
    Ptr value_initialized{};
    Ptr from_null(nullptr);
    Ptr assigned{};
    assigned = nullptr;
    BOOST_CHECK(value_initialized == nullptr);
    BOOST_CHECK(from_null == nullptr);
    BOOST_CHECK(assigned == nullptr);
    BOOST_CHECK(!static_cast<bool>(value_initialized));
    BOOST_CHECK(value_initialized == from_null);
    BOOST_CHECK(!(value_initialized != from_null));
}

template <typename Alloc>
void check_allocator_basics(Alloc alloc) {
    using traits = std::allocator_traits<Alloc>;
    using pointer = typename traits::pointer;

    static_assert(std::is_same_v<typename Alloc::value_type, typename traits::value_type>);
    static_assert(allocator_traits_round_trip<Alloc>());
    static_assert(simple_allocator<Alloc>);
    static_assert(std::copy_constructible<Alloc>);
    static_assert(std::equality_comparable<Alloc>);
    static_assert(noexcept(std::declval<Alloc&>().deallocate(std::declval<pointer>(), 1)));

    Alloc copied(alloc);
    Alloc moved(std::move(copied));
    BOOST_CHECK(copied == alloc);
    BOOST_CHECK(moved == alloc);
    BOOST_CHECK(moved == copied);

    typename std::allocator_traits<Alloc>::template rebind_alloc<char> rebound(alloc);
    BOOST_CHECK(rebound == alloc);
    BOOST_CHECK(Alloc(rebound) == alloc);

    pointer first = traits::allocate(alloc, 1);
    pointer second = traits::allocate(alloc, 3);
    traits::construct(alloc, std::to_address(first), typename Alloc::value_type{});
    BOOST_CHECK(std::to_address(first) != nullptr);
    BOOST_CHECK(std::to_address(second) != nullptr);
    BOOST_CHECK(*first == typename Alloc::value_type{});
    traits::destroy(alloc, std::to_address(first));
    traits::deallocate(alloc, first, 1);
    traits::deallocate(alloc, second, 3);

    pointer hinted = traits::allocate(alloc, 1, typename traits::const_void_pointer{});
    traits::deallocate(alloc, hinted, 1);

    const Alloc selected = traits::select_on_container_copy_construction(alloc);
    if constexpr (Alloc::keeps_allocator_on_copy_construction) {
        BOOST_CHECK(selected == alloc);
    } else {
        BOOST_CHECK(selected != alloc);
    }
}

BOOST_AUTO_TEST_CASE(allocator_requirements_test) {
    check_nullable_pointer<fancy_pointer<int>>();
    check_nullable_pointer<fancy_pointer<const int>>();
    check_nullable_pointer<fancy_pointer<void>>();
    check_nullable_pointer<fancy_pointer<const void>>();

    int values[3] = {1, 2, 3};
    fancy_pointer<int> ptr = fancy_pointer<int>::pointer_to(values[0]);
    BOOST_CHECK(std::pointer_traits<fancy_pointer<int>>::pointer_to(values[0]) == ptr);
    BOOST_CHECK(std::to_address(ptr) == values);
    BOOST_CHECK(std::addressof(*(ptr + 2)) == std::addressof(*ptr) + 2);
    BOOST_CHECK(*(ptr + 1) == 2);
    BOOST_CHECK(ptr[2] == 3);
    BOOST_CHECK((ptr + 2) - ptr == 2);
    fancy_pointer<int> advanced = ptr;
    advanced += 2;
    BOOST_CHECK(*advanced == 3);
    --advanced;
    BOOST_CHECK(*advanced == 2);
    BOOST_CHECK(ptr < advanced);
    fancy_pointer<const int> const_ptr = ptr;
    fancy_pointer<void> void_ptr = ptr;
    fancy_pointer<const void> const_void_ptr = void_ptr;
    BOOST_CHECK(const_ptr == ptr);
    BOOST_CHECK(static_cast<bool>(void_ptr));
    BOOST_CHECK(static_cast<bool>(const_void_ptr));
    BOOST_CHECK(std::to_address(const_void_ptr) == values);

    allocation_registry& registry = fresh_registry();
    check_allocator_basics(tracking_allocator<int>(registry));
    BOOST_CHECK(registry.clean());

    allocation_registry& fancy_registry = fresh_registry();
    check_allocator_basics(fancy_allocator<int>(fancy_registry));
    BOOST_CHECK(fancy_registry.clean());

    allocation_registry& poison_registry = fresh_registry();
    check_allocator_basics(poison_allocator<int>(poison_registry));
    BOOST_CHECK(poison_registry.clean());

    check_allocator_basics(always_equal_allocator<int>{});
    check_allocator_basics(propagating_allocator<int>{});
    check_allocator_basics(fresh_copy_allocator<int>{});

    static_assert(!tracking_allocator<int>::propagate_on_container_copy_assignment::value);
    static_assert(!tracking_allocator<int>::propagate_on_container_move_assignment::value);
    static_assert(!tracking_allocator<int>::propagate_on_container_swap::value);
    static_assert(!tracking_allocator<int>::is_always_equal::value);
    static_assert(propagating_allocator<int>::propagate_on_container_copy_assignment::value);
    static_assert(propagating_allocator<int>::propagate_on_container_move_assignment::value);
    static_assert(propagating_allocator<int>::propagate_on_container_swap::value);
    static_assert(always_equal_allocator<int>::is_always_equal::value);
    BOOST_CHECK(always_equal_allocator<int>{} == always_equal_allocator<int>{});

    allocation_registry& left = fresh_registry();
    allocation_registry& right = fresh_registry();
    tracking_allocator<int> a(left);
    tracking_allocator<int> b(right);
    BOOST_CHECK(a != b);
    auto* memory = a.allocate(1);
    b.deallocate(memory, 1);
    BOOST_CHECK_EQUAL(right.mismatches, 1);
    BOOST_CHECK(left.clean());

    allocation_registry& limited = fresh_registry();
    limited.max_allocation = 2;
    limited.allocation_limit = 1;
    tracking_allocator<int> limited_alloc(limited);
    BOOST_CHECK_EQUAL(limited_alloc.max_size(), 2);
    auto* only = limited_alloc.allocate(1);
    BOOST_CHECK_THROW(limited_alloc.allocate(1), std::bad_alloc);
    limited_alloc.deallocate(only, 1);
    BOOST_CHECK(limited.clean());
}

BOOST_AUTO_TEST_CASE(tracking_allocator_container_test) {
    allocation_registry& registry = fresh_registry();
    {
        order_statistic_tree<std::string, tracking_allocator<std::string>> tree{
            tracking_allocator<std::string>(registry)};
        tree.push_back("a");
        tree.push_back("b");
        tree.push_back("c");
        BOOST_CHECK_EQUAL(tree.size(), 3);
        BOOST_CHECK_EQUAL(tree.front(), "a");
        BOOST_CHECK_EQUAL(tree.back(), "c");
        tree.pop_front();
        BOOST_CHECK_EQUAL(tree.front(), "b");
    }
    BOOST_CHECK(registry.clean());
}
