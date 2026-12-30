#define BOOST_TEST_MODULE containers/order_statistic_tree allocator tests
#include <common.hpp>
#include <containers/allocators.hpp>
#include <containers/order_statistic_tree.hpp>
#include <limits>
#include <list>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace utils;
using namespace utils::test;

namespace {
    int copies = 0;
    int throw_on = -1;

    struct Boom {
        int v = 0;
        Boom() = default;
        Boom(int value) : v(value) {}
        Boom(const Boom& other) : v(other.v) {
            if (throw_on >= 0 && ++copies == throw_on) throw std::runtime_error("boom");
        }
        Boom(Boom&& other) noexcept : v(other.v) {}
        Boom& operator=(const Boom&) = default;
        Boom& operator=(Boom&&) = default;
    };

    struct NoDefault {
        int v;
        explicit NoDefault(int value) : v(value) {}
        NoDefault(const NoDefault&) = default;
        NoDefault(NoDefault&&) = default;
    };

    void arm_throw(int nth_copy) {
        copies = 0;
        throw_on = nth_copy;
    }

    void disarm_throw() {
        throw_on = -1;
        copies = 0;
    }

    template <typename Tree, typename Range>
    void check_contents(const Tree& tree, const Range& expected) {
        BOOST_CHECK_EQUAL(tree.size(), expected.size());
        BOOST_CHECK_EQUAL(tree.empty(), expected.empty());
        if (tree.size() != expected.size()) return;
        auto it = tree.begin();
        for (const auto& value : expected) {
            BOOST_CHECK(it != tree.end());
            if (it == tree.end()) return;
            BOOST_CHECK_EQUAL(*it, value);
            ++it;
        }
        BOOST_CHECK(it == tree.end());
        if (!tree.empty()) {
            BOOST_CHECK_EQUAL(tree.front(), expected.front());
            BOOST_CHECK_EQUAL(tree.back(), expected.back());
            auto last = tree.end();
            --last;
            BOOST_CHECK_EQUAL(*last, tree.back());
            BOOST_CHECK_EQUAL(*tree.begin(), tree.front());
        }
    }

    template <typename Alloc>
    void check_sequence_ops(allocation_registry& registry) {
        using Tree = order_statistic_tree<int, Alloc>;
        {
            Tree tree{Alloc(registry)};
            for (int i = 0; i < 12; ++i) tree.push_back(i);
            tree.push_front(-1);
            tree.emplace(1, 100);
            check_contents(tree, std::vector<int>{-1, 100, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
            tree.pop_front();
            tree.erase(0);
            tree.pop_back();
            check_contents(tree, std::vector<int>{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10});
            BOOST_CHECK(tree.upper_bound(std::numeric_limits<std::size_t>::max()) == tree.end());
            BOOST_CHECK(tree.upper_bound(tree.size() - 1) == tree.end());
            BOOST_CHECK_EQUAL(*tree.upper_bound(0), 1);
            tree.clear();
            BOOST_CHECK(tree.empty());
            BOOST_CHECK(tree.begin() == tree.end());
            tree.push_back(7);
            check_contents(tree, std::vector<int>{7});
        }
        BOOST_CHECK(registry.clean());
        BOOST_CHECK_EQUAL(registry.mismatches, 0);
    }
}

BOOST_AUTO_TEST_CASE(allocator_sequence_test) {
    allocation_registry& tracking = fresh_registry();
    check_sequence_ops<tracking_allocator<int>>(tracking);

    allocation_registry& poisoned = fresh_registry();
    check_sequence_ops<poison_allocator<int>>(poisoned);

}

BOOST_AUTO_TEST_CASE(last_element_removal_test) {
    allocation_registry& registry = fresh_registry();
    using Tree = order_statistic_tree<int, tracking_allocator<int>>;
    for (int n = 1; n <= 32; ++n) {
        {
            Tree tree{tracking_allocator<int>(registry)};
            for (int i = 0; i < n; ++i) tree.push_back(i);
            for (int remaining = n; remaining > 0; --remaining) {
                BOOST_CHECK_EQUAL(tree.size(), static_cast<std::size_t>(remaining));
                BOOST_CHECK_EQUAL(tree.back(), remaining - 1);
                auto last = tree.end();
                --last;
                BOOST_CHECK_EQUAL(*last, tree.back());
                if (remaining % 3 == 0) {
                    auto node = tree.extract();
                    BOOST_CHECK_EQUAL(node.value(), remaining - 1);
                } else if (remaining % 3 == 1) {
                    tree.erase(tree.size() - 1);
                } else {
                    tree.pop_back();
                }
            }
            BOOST_CHECK(tree.empty());
            BOOST_CHECK_EQUAL(tree.size(), 0);
            BOOST_CHECK(tree.begin() == tree.end());
            tree.clear();
            BOOST_CHECK(tree.begin() == tree.end());
            tree.push_back(n);
            BOOST_CHECK_EQUAL(tree.front(), n);
        }
        BOOST_CHECK(registry.clean());
    }
}

BOOST_AUTO_TEST_CASE(assignment_allocator_test) {
    {
        allocation_registry& left = fresh_registry();
        allocation_registry& right = fresh_registry();
        using Tree = order_statistic_tree<int, tracking_allocator<int>>;
        {
            Tree a{tracking_allocator<int>(left)};
            a.push_back(1); a.push_back(2); a.push_back(3);
            Tree b{tracking_allocator<int>(right)};
            b.push_back(8); b.push_back(9);
            a = b;
            BOOST_CHECK(a.get_allocator().registry() == &left);
            check_contents(a, std::vector<int>{8, 9});
            check_contents(b, std::vector<int>{8, 9});
            a = a;
            check_contents(a, std::vector<int>{8, 9});
            Tree empty{tracking_allocator<int>(left)};
            a.pop_back();
            a = empty;
            BOOST_CHECK(a.empty());
            BOOST_CHECK(a.begin() == a.end());
            a.push_back(4);
            check_contents(a, std::vector<int>{4});
        }
        BOOST_CHECK(left.clean());
        BOOST_CHECK(right.clean());
    }
    {
        allocation_registry& left = fresh_registry();
        allocation_registry& right = fresh_registry();
        using Tree = order_statistic_tree<int, propagating_allocator<int>>;
        {
            Tree a{propagating_allocator<int>(left)};
            a.push_back(1); a.push_back(2); a.push_back(3);
            Tree b{propagating_allocator<int>(right)};
            b.push_back(4); b.push_back(5);
            a = b;
            BOOST_CHECK(a.get_allocator().registry() == &right);
            check_contents(a, std::vector<int>{4, 5});
            BOOST_CHECK(left.live.empty());
            BOOST_CHECK_EQUAL(left.mismatches, 0);
            a.push_back(6);
            check_contents(a, std::vector<int>{4, 5, 6});
            a = a;
            check_contents(a, std::vector<int>{4, 5, 6});

            Tree empty_dst{propagating_allocator<int>(left)};
            empty_dst = b;
            BOOST_CHECK(empty_dst.get_allocator().registry() == &right);
            check_contents(empty_dst, std::vector<int>{4, 5});

            Tree empty_src{propagating_allocator<int>(left)};
            a = empty_src;
            BOOST_CHECK(a.get_allocator().registry() == &left);
            BOOST_CHECK(a.empty());
            BOOST_CHECK(a.begin() == a.end());
        }
        BOOST_CHECK(left.clean());
        BOOST_CHECK(right.clean());
    }
    {
        allocation_registry& left = fresh_registry();
        allocation_registry& right = fresh_registry();
        using Tree = order_statistic_tree<int, tracking_allocator<int>>;
        {
            Tree a{tracking_allocator<int>(left)};
            a.push_back(1); a.push_back(2);
            Tree b{tracking_allocator<int>(right)};
            b.push_back(7); b.push_back(8); b.push_back(9);
            a = std::move(b);
            BOOST_CHECK(a.get_allocator().registry() == &left);
            check_contents(a, std::vector<int>{7, 8, 9});
        }
        BOOST_CHECK(left.clean());
        BOOST_CHECK(right.clean());
    }
    {
        allocation_registry& left = fresh_registry();
        allocation_registry& right = fresh_registry();
        using Tree = order_statistic_tree<int, propagating_allocator<int>>;
        {
            Tree a{propagating_allocator<int>(left)};
            a.push_back(1); a.push_back(2);
            Tree b{propagating_allocator<int>(right)};
            b.push_back(7); b.push_back(8); b.push_back(9);
            a = std::move(b);
            BOOST_CHECK(a.get_allocator().registry() == &right);
            check_contents(a, std::vector<int>{7, 8, 9});
            BOOST_CHECK_EQUAL(left.mismatches, 0);
            BOOST_CHECK_EQUAL(right.mismatches, 0);
        }
        BOOST_CHECK(left.clean());
        BOOST_CHECK(right.clean());
    }
    {
        allocation_registry& left = fresh_registry();
        allocation_registry& right = fresh_registry();
        using Tree = order_statistic_tree<int, propagating_allocator<int>>;
        {
            Tree a{propagating_allocator<int>(left)};
            a.push_back(1);
            Tree b{propagating_allocator<int>(right)};
            b.push_back(2); b.push_back(3);
            a.swap(b);
            BOOST_CHECK(a.get_allocator().registry() == &right);
            BOOST_CHECK(b.get_allocator().registry() == &left);
            check_contents(a, std::vector<int>{2, 3});
            check_contents(b, std::vector<int>{1});
        }
        BOOST_CHECK(left.clean());
        BOOST_CHECK(right.clean());
    }
    {
        allocation_registry& source = fresh_registry();
        using Tree = order_statistic_tree<int, fresh_copy_allocator<int>>;
        allocation_registry* copied = nullptr;
        {
            Tree src{fresh_copy_allocator<int>(source)};
            src.push_back(1); src.push_back(2);
            Tree dst(src);
            copied = dst.get_allocator().registry();
            BOOST_CHECK(copied != &source);
            check_contents(dst, std::vector<int>{1, 2});
            check_contents(src, std::vector<int>{1, 2});
        }
        BOOST_CHECK(source.clean());
        BOOST_CHECK(copied->clean());
    }
    {
        allocation_registry& registry = fresh_registry();
        using Tree = order_statistic_tree<int, fancy_allocator<int>>;
        {
            Tree a{fancy_allocator<int>(registry)};
            a.push_back(1); a.push_back(2); a.push_front(0);
            BOOST_CHECK_EQUAL(a.size(), 3);
            BOOST_CHECK_EQUAL(a[0], 0);
            BOOST_CHECK_EQUAL(a.front(), 0);
            BOOST_CHECK_EQUAL(a.back(), 2);
            a.pop_back();
            a.erase(0);
            BOOST_CHECK_EQUAL(a.size(), 1);
            BOOST_CHECK_EQUAL(a[0], 1);
            Tree b{fancy_allocator<int>(registry)};
            b.push_back(4); b.push_back(5);
            a = b;
            BOOST_CHECK_EQUAL(a.size(), 2);
            BOOST_CHECK_EQUAL(a[0], 4);
            BOOST_CHECK_EQUAL(a[1], 5);
            a = a;
            BOOST_CHECK_EQUAL(a.front(), 4);
            Tree c(a);
            BOOST_CHECK_EQUAL(c.size(), 2);
            BOOST_CHECK_EQUAL(c.back(), 5);
            a.clear();
            BOOST_CHECK(a.empty());
            a.push_back(9);
            BOOST_CHECK_EQUAL(a[0], 9);
        }
        BOOST_CHECK(registry.clean());
        BOOST_CHECK_EQUAL(registry.mismatches, 0);
    }
}

BOOST_AUTO_TEST_CASE(front_insertion_test) {
    allocation_registry& registry = fresh_registry();
    using Tree = order_statistic_tree<NoDefault, tracking_allocator<NoDefault>>;
    {
        Tree tree{tracking_allocator<NoDefault>(registry)};
        tree.emplace_back(1);
        tree.emplace_front(2);
        tree.push_front(NoDefault(3));
        BOOST_CHECK_EQUAL(tree.size(), 3);
        BOOST_CHECK_EQUAL(tree[0].v, 3);
        BOOST_CHECK_EQUAL(tree[1].v, 2);
        BOOST_CHECK_EQUAL(tree[2].v, 1);
    }
    BOOST_CHECK(registry.clean());
}

BOOST_AUTO_TEST_CASE(throwing_insertion_test) {
    auto check_insertion = [](auto&& insert) {
        allocation_registry& registry = fresh_registry();
        using Tree = order_statistic_tree<Boom, tracking_allocator<Boom>>;
        {
            Tree tree{tracking_allocator<Boom>(registry)};
            tree.emplace_back(1);
            tree.emplace_back(2);
            tree.emplace_back(3);
            const std::size_t live_before = registry.live.size();
            Boom value{9};
            arm_throw(1);
            BOOST_CHECK_THROW(insert(tree, value), std::runtime_error);
            disarm_throw();
            BOOST_CHECK_EQUAL(tree.size(), 3);
            BOOST_CHECK_EQUAL(tree[0].v, 1);
            BOOST_CHECK_EQUAL(tree[1].v, 2);
            BOOST_CHECK_EQUAL(tree[2].v, 3);
            BOOST_CHECK_EQUAL(registry.live.size(), live_before);
            BOOST_CHECK_EQUAL(registry.mismatches, 0);
        }
        BOOST_CHECK(registry.clean());
    };

    check_insertion([](auto& tree, const Boom& value) { tree.push_back(value); });
    check_insertion([](auto& tree, const Boom& value) { tree.push_front(value); });
    check_insertion([](auto& tree, const Boom& value) { tree.emplace(1, value); });
    check_insertion([](auto& tree, const Boom& value) { tree.emplace(tree.begin(), value); });
    check_insertion([](auto& tree, const Boom& value) { tree.emplace(tree.size(), value); });
}

BOOST_AUTO_TEST_CASE(throwing_construction_and_assignment_test) {
    {
        allocation_registry& registry = fresh_registry();
        using Tree = order_statistic_tree<Boom, tracking_allocator<Boom>>;
        std::vector<Boom> values;
        values.emplace_back(1); values.emplace_back(2); values.emplace_back(3); values.emplace_back(4);
        for (int nth : {1, 2, 3, 4}) {
            arm_throw(nth);
            BOOST_CHECK_THROW(Tree(values.begin(), values.end(), tracking_allocator<Boom>(registry)), std::runtime_error);
            disarm_throw();
            BOOST_CHECK(registry.clean());
        }
        std::list<Boom> listed;
        listed.emplace_back(1); listed.emplace_back(2); listed.emplace_back(3);
        arm_throw(2);
        BOOST_CHECK_THROW(Tree(listed.begin(), listed.end(), tracking_allocator<Boom>(registry)), std::runtime_error);
        disarm_throw();
        BOOST_CHECK(registry.clean());

        arm_throw(2);
        BOOST_CHECK_THROW(Tree(3, Boom{5}, tracking_allocator<Boom>(registry)), std::runtime_error);
        disarm_throw();
        BOOST_CHECK(registry.clean());
    }
    {
        allocation_registry& registry = fresh_registry();
        using Tree = order_statistic_tree<Boom, tracking_allocator<Boom>>;
        {
            Tree src{tracking_allocator<Boom>(registry)};
            src.emplace_back(1); src.emplace_back(2); src.emplace_back(3);
            const std::size_t live_before = registry.live.size();
            arm_throw(2);
            BOOST_CHECK_THROW(Tree dst(src), std::runtime_error);
            disarm_throw();
            BOOST_CHECK_EQUAL(src.size(), 3);
            BOOST_CHECK_EQUAL(src[0].v, 1);
            BOOST_CHECK_EQUAL(src[2].v, 3);
            BOOST_CHECK_EQUAL(registry.live.size(), live_before);
        }
        BOOST_CHECK(registry.clean());
    }
    {
        allocation_registry& registry = fresh_registry();
        using Tree = order_statistic_tree<Boom, tracking_allocator<Boom>>;
        {
            Tree dst{tracking_allocator<Boom>(registry)};
            dst.emplace_back(8); dst.emplace_back(9);
            Tree src{tracking_allocator<Boom>(registry)};
            src.emplace_back(1); src.emplace_back(2); src.emplace_back(3);
            arm_throw(2);
            BOOST_CHECK_THROW(dst = src, std::runtime_error);
            disarm_throw();
            BOOST_CHECK_EQUAL(dst.size(), 2);
            BOOST_CHECK_EQUAL(dst[0].v, 8);
            BOOST_CHECK_EQUAL(dst[1].v, 9);
            BOOST_CHECK_EQUAL(src.size(), 3);
        }
        BOOST_CHECK(registry.clean());
    }
    {
        allocation_registry& left = fresh_registry();
        allocation_registry& right = fresh_registry();
        using Tree = order_statistic_tree<Boom, propagating_allocator<Boom>>;
        {
            Tree dst{propagating_allocator<Boom>(left)};
            dst.emplace_back(1); dst.emplace_back(2); dst.emplace_back(3);
            Tree src{propagating_allocator<Boom>(right)};
            src.emplace_back(4); src.emplace_back(5);
            arm_throw(1);
            BOOST_CHECK_THROW(dst = src, std::runtime_error);
            disarm_throw();
            BOOST_CHECK(dst.get_allocator().registry() == &left);
            BOOST_CHECK_EQUAL(dst.size(), 3);
            BOOST_CHECK_EQUAL(dst[0].v, 1);
            BOOST_CHECK_EQUAL(dst[2].v, 3);
            BOOST_CHECK_EQUAL(left.mismatches, 0);
            BOOST_CHECK_EQUAL(right.mismatches, 0);
        }
        BOOST_CHECK(left.clean());
        BOOST_CHECK(right.clean());
    }
    {
        allocation_registry& registry = fresh_registry();
        using Tree = order_statistic_tree<Boom, tracking_allocator<Boom>>;
        {
            Tree tree{tracking_allocator<Boom>(registry)};
            tree.emplace_back(1); tree.emplace_back(2);
            std::vector<Boom> values;
            values.emplace_back(3); values.emplace_back(4); values.emplace_back(5);
            const std::size_t live_before = registry.live.size();
            arm_throw(2);
            BOOST_CHECK_THROW(tree.assign_range(values), std::runtime_error);
            disarm_throw();
            BOOST_CHECK_EQUAL(tree.size(), 2);
            BOOST_CHECK_EQUAL(tree[0].v, 1);
            BOOST_CHECK_EQUAL(tree[1].v, 2);
            BOOST_CHECK_EQUAL(registry.live.size(), live_before);

            arm_throw(2);
            BOOST_CHECK_THROW(tree.insert_range(1, values), std::runtime_error);
            disarm_throw();
            BOOST_CHECK_EQUAL(tree.size(), 2);
            BOOST_CHECK_EQUAL(tree[0].v, 1);
            BOOST_CHECK_EQUAL(registry.live.size(), live_before);
        }
        BOOST_CHECK(registry.clean());
    }
}

BOOST_AUTO_TEST_CASE(allocation_failure_test) {
    allocation_registry& registry = fresh_registry();
    using Tree = order_statistic_tree<int, tracking_allocator<int>>;
    registry.allocation_limit = 0;
    BOOST_CHECK_THROW(Tree(tracking_allocator<int>(registry)), std::bad_alloc);
    BOOST_CHECK(registry.clean());

    registry.allocation_limit = std::numeric_limits<std::size_t>::max();
    {
        Tree tree{tracking_allocator<int>(registry)};
        tree.push_back(1);
        tree.push_back(2);
        const std::size_t live_before = registry.live.size();
        registry.allocation_limit = registry.allocations;
        BOOST_CHECK_THROW(tree.push_back(3), std::bad_alloc);
        BOOST_CHECK_THROW(tree.push_front(0), std::bad_alloc);
        BOOST_CHECK_THROW(tree.emplace(1, 9), std::bad_alloc);
        BOOST_CHECK_EQUAL(tree.size(), 2);
        BOOST_CHECK_EQUAL(tree[0], 1);
        BOOST_CHECK_EQUAL(tree[1], 2);
        BOOST_CHECK_EQUAL(registry.live.size(), live_before);
        registry.allocation_limit = std::numeric_limits<std::size_t>::max();
        tree.push_back(3);
        check_contents(tree, std::vector<int>{1, 2, 3});
    }
    BOOST_CHECK(registry.clean());
}

BOOST_AUTO_TEST_CASE(node_handle_and_merge_test) {
    allocation_registry& registry = fresh_registry();
    using Tree = order_statistic_tree<int, tracking_allocator<int>>;
    {
        Tree a{tracking_allocator<int>(registry)};
        a.push_back(1); a.push_back(2); a.push_back(3);
        Tree b{tracking_allocator<int>(registry)};
        auto node = a.extract();
        BOOST_CHECK_EQUAL(node.value(), 3);
        check_contents(a, std::vector<int>{1, 2});
        b.insert(std::move(node));
        check_contents(b, std::vector<int>{3});
        BOOST_CHECK(node.empty());

        Tree c{tracking_allocator<int>(registry)};
        c.push_back(4); c.push_back(5);
        a.merge(c);
        check_contents(a, std::vector<int>{1, 2, 4, 5});
        BOOST_CHECK(c.empty());

        Tree d = a.split(2);
        check_contents(a, std::vector<int>{1, 2});
        check_contents(d, std::vector<int>{5});
        BOOST_CHECK(a.get_allocator() == d.get_allocator());
    }
    BOOST_CHECK(registry.clean());
}

BOOST_AUTO_TEST_CASE(always_equal_allocator_test) {
    using Tree = order_statistic_tree<std::string, always_equal_allocator<std::string>>;
    Tree a;
    a.push_back("a");
    a.push_back("b");
    Tree b;
    b.push_back("c");
    BOOST_CHECK(a.get_allocator() == b.get_allocator());
    a = std::move(b);
    check_contents(a, std::vector<std::string>{"c"});
    a.swap(b);
    BOOST_CHECK(a.empty());
    check_contents(b, std::vector<std::string>{"c"});
}
