#define BOOST_TEST_MODULE containers/order_statistic_tree.hpp
#include <common.hpp>
#include <containers/allocators.hpp>
#include <containers/order_statistic_tree.hpp>
#include <string>
#include <map>
#include <algorithm>
#include <array>
#include <string_view>
#include <vector>
#include <iterator>
#include <utility>
#include <list>
#include <limits>
#include <stdexcept>
#include <ostream>

using namespace utils;

using OST = order_statistic_tree<std::string>;
using OSTT = detail::test::order_statistic_tree;

namespace utils::detail::test {
    struct order_statistic_tree {
        struct node_info {
            std::size_t rank, left_size, right_size, size, left_height, right_height, height;
        };
        template <typename Tree>
        using report_type = std::map<typename Tree::node::pointer, node_info>;
        template <typename Tree>
        static bool do_build_report(const Tree& t, report_type<Tree>& report, typename Tree::node::pointer nd) {
            if (!nd) return true;
            if (report.contains(nd)) return false;
            report.emplace(nd, node_info{});
            if (!do_build_report(t, report, nd->left) || !do_build_report(t, report, nd->right)) return false;
            node_info info;
            info.rank = 0;
            info.left_size = report[nd->left].size;
            info.right_size = report[nd->right].size;
            info.size = info.left_size + info.right_size + 1;
            info.left_height = report[nd->left].height;
            info.right_height = report[nd->right].height;
            info.height = std::max(info.left_height, info.right_height) + 1;
            report[nd] = info;
            return true;
        }
        template <typename Tree>
        static report_type<Tree> build_report(const Tree& t) {
            report_type<Tree> report;
            report.emplace(nullptr, node_info{});
            if (!do_build_report(t, report, t.root_)) return report;
            for (auto& [nd, info] : report) {
                if (!nd) continue;
                const auto parent_info_it = report.find(nd->parent);
                if (parent_info_it != report.end()) {
                    const node_info& parent_info = parent_info_it->second;
                    info.rank = parent_info.size - parent_info.right_size;
                }
                info.rank += info.left_size;
            }
            return report;
        }
        static std::string root_value(const OST& t) { return t.root_->get_value(); }
        template <typename Tree>
        static void check_invariants(const Tree& t) {
            const report_type<Tree> report = build_report(t);
            const bool acyclic = report.contains(t.root_) && report.at(t.root_).size != 0;
            BOOST_CHECK(acyclic);
            if (!acyclic) return;
            BOOST_CHECK(report.contains(t.end_));
            BOOST_CHECK_EQUAL(t.height(), report.at(t.root_).height);
            for (const auto& [nd, info] : report) {
                if (!nd) continue;
                BOOST_TEST_CONTEXT("rank = " << info.rank) {
                    BOOST_CHECK_EQUAL(nd->left_size, info.left_size);
                    const std::ptrdiff_t balance = info.right_height - info.left_height;
                    BOOST_CHECK_EQUAL(nd->balance, balance);
                    BOOST_CHECK_GE(balance, -1); BOOST_CHECK_LE(balance, 1);
                    if (nd->left) BOOST_CHECK(nd->left->parent == nd);
                    if (nd->right) BOOST_CHECK(nd->right->parent == nd);
                }
            }
        }
    };
}

#define VALUES_INIT "zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"
static constexpr std::array<std::string_view, 10> values{VALUES_INIT};

template <typename Tree>
static void empty_check(const Tree& t, bool empty = true) {
    BOOST_CHECK_EQUAL(t.empty(), empty);
    BOOST_CHECK_EQUAL(t.size() == 0, empty);
    BOOST_CHECK_EQUAL(t.begin() == t.end(), empty);
    if (empty) BOOST_CHECK_THROW(t.at(0), std::out_of_range);
    BOOST_CHECK_EQUAL(t.lookup(0).has_value(), !empty);
}
template <typename Tree, typename Value>
static void element_check(const Tree& t, std::size_t i, const Value& value) {
    BOOST_CHECK_EQUAL(t[i], value);
    BOOST_CHECK_EQUAL(t.at(i), value);
    BOOST_CHECK_EQUAL(*t.lookup(i), value);
    BOOST_CHECK_EQUAL(*t.find(i), value);
    BOOST_CHECK_EQUAL(*t.lower_bound(i), value);
}
static void core_check(const OST& t) {
    BOOST_CALL_TEST_PROC(empty_check, t, false);
    BOOST_CHECK_EQUAL(t.size(), values.size());
    BOOST_CHECK_GE(t.max_size(), t.size());
    BOOST_CHECK_EQUAL(t.front(), values.front());
    BOOST_CHECK_EQUAL(t.back(), values.back());
    BOOST_CHECK(t.get_allocator() == std::allocator<std::string>{});
    BOOST_CHECK(OST::key_comp()(0, 1));
    BOOST_CHECK(t.contains(0));
    BOOST_CHECK(t.contains(values.size() - 1));
    BOOST_CHECK(!t.contains(values.size()));
    BOOST_CHECK_EQUAL(t.count(0), 1);
    BOOST_CHECK_EQUAL(t.count(values.size()), 0);
    BOOST_CHECK(!t.lookup(values.size()).has_value());
    BOOST_CHECK(t.find(values.size()) == t.end());
    BOOST_CHECK_THROW(t.at(values.size()), std::out_of_range);
    for (std::size_t i = 0; i < values.size(); ++i) {
        BOOST_CALL_TEST_PROC(element_check, t, i, values[i]);
        if (i+1 != values.size()) BOOST_CHECK_EQUAL(*t.upper_bound(i), values[i+1]);
        BOOST_CHECK_EQUAL_COLLECTIONS(t.equal_range(i).first, t.equal_range(i).second, values.begin() + i, values.begin() + i + 1);
    }
    BOOST_CHECK_EQUAL_COLLECTIONS(t.begin(), t.end(), values.begin(), values.end());
    BOOST_CHECK_EQUAL_COLLECTIONS(t.cbegin(), t.cend(), values.begin(), values.end());
    const std::vector<std::string_view> reversed(values.rbegin(), values.rend());
    BOOST_CHECK_EQUAL_COLLECTIONS(t.rbegin(), t.rend(), reversed.begin(), reversed.end());
    BOOST_CHECK_EQUAL_COLLECTIONS(t.crbegin(), t.crend(), reversed.begin(), reversed.end());
    auto it = t.begin();
    BOOST_CHECK_EQUAL(it->size(), values.front().size());
    ++it;
    BOOST_CHECK_EQUAL(*it, values[1]);
    --it;
    BOOST_CHECK_EQUAL(*it, values[0]);
    OST::const_iterator cit = t.begin();
    BOOST_CHECK_EQUAL(*cit, values.front());
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
}
template <typename Tree>
static void contents_check(const Tree& t, const std::vector<typename Tree::value_type>& expected) {
    if (expected.empty()) {
        BOOST_CALL_TEST_PROC(empty_check, t);
    } else {
        BOOST_CHECK_EQUAL(t.size(), expected.size());
        BOOST_CHECK_EQUAL(t.empty(), false);
        if (t.size() == expected.size()) {
            for (std::size_t i = 0; i < expected.size(); ++i) {
                BOOST_CALL_TEST_PROC(element_check, t, i, expected[i]);
                if (i + 1 != expected.size()) BOOST_CHECK_EQUAL(*t.upper_bound(i), expected[i + 1]);
            }
            BOOST_CHECK_EQUAL(t.front(), expected.front());
            BOOST_CHECK_EQUAL(t.back(), expected.back());
            BOOST_CHECK(t.upper_bound(std::numeric_limits<std::size_t>::max()) == t.end());
            BOOST_CHECK(t.upper_bound(t.size() - 1) == t.end());
            if constexpr (std::is_pointer_v<typename Tree::node::pointer>) {
                BOOST_CHECK_EQUAL_COLLECTIONS(t.begin(), t.end(), expected.begin(), expected.end());
            }
        }
    }
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
}
struct stop_traverser {
    constexpr auto operator()(const OST&, OST::node_info) const noexcept {
        return binary_tree_traverse_direction_type::stop;
    }
};
struct node_value_strategy {
    using result_type = std::string;
    template <typename D, typename L, typename R>
    static result_type operator()(const OST&, const OST::node_info* info, D, L, R) {
        return (**info)->get_value();
    }
};
template <typename Tree>
static void clear_check(Tree& t) {
    t.clear();
    BOOST_CALL_TEST_PROC(empty_check, t);
}

static void registry_check(const test::allocation_registry& registry) {
    BOOST_CHECK(registry.clean());
    BOOST_CHECK_EQUAL(registry.mismatches, 0);
}

static int boom_copies = 0;
static int boom_throw_on = -1;

struct Boom {
    int v = 0;
    Boom() = default;
    Boom(int value) : v(value) {}
    Boom(const Boom& other) : v(other.v) {
        if (boom_throw_on >= 0 && ++boom_copies == boom_throw_on) throw std::runtime_error("boom");
    }
    Boom(Boom&& other) noexcept : v(other.v) {}
    Boom& operator=(const Boom&) = default;
    Boom& operator=(Boom&&) = default;
    friend bool operator==(const Boom& lhs, const Boom& rhs) { return lhs.v == rhs.v; }
    friend std::ostream& operator<<(std::ostream& os, const Boom& value) { return os << value.v; }
};

struct NoDefault {
    int v;
    explicit NoDefault(int value) : v(value) {}
    NoDefault(const NoDefault&) = default;
    NoDefault(NoDefault&&) = default;
    friend bool operator==(const NoDefault& lhs, const NoDefault& rhs) { return lhs.v == rhs.v; }
    friend std::ostream& operator<<(std::ostream& os, const NoDefault& value) { return os << value.v; }
};

static void arm_throw(int nth_copy) {
    boom_copies = 0;
    boom_throw_on = nth_copy;
}
static void disarm_throw() {
    boom_throw_on = -1;
    boom_copies = 0;
}

template <typename Alloc>
static void sequence_ops_check(test::allocation_registry& registry) {
    using Tree = order_statistic_tree<int, Alloc>;
    {
        Tree tree{Alloc(registry)};
        for (int i = 0; i < 12; ++i) tree.push_back(i);
        tree.push_front(-1);
        tree.emplace(1, 100);
        BOOST_CALL_TEST_PROC(contents_check, tree, std::vector<int>{-1, 100, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
        tree.pop_front();
        tree.erase(0);
        tree.pop_back();
        BOOST_CALL_TEST_PROC(contents_check, tree, std::vector<int>{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10});
        BOOST_CALL_TEST_PROC(clear_check, tree);
        tree.push_back(7);
        BOOST_CALL_TEST_PROC(contents_check, tree, std::vector<int>{7});
    }
    BOOST_CALL_TEST_PROC(registry_check, registry);
}

BOOST_AUTO_TEST_SUITE(basic_tests)
BOOST_AUTO_TEST_CASE(constructor_test) {
    {
        const OST t;
        BOOST_CALL_TEST_PROC(empty_check, t);
    }
    {
        const OST t(values.begin(), values.end());
        BOOST_CALL_TEST_PROC(core_check, t);
    }
    {
        const OST t{VALUES_INIT};
        BOOST_CALL_TEST_PROC(core_check, t);
    }
    {
        const OST t(std::from_range, values);
        BOOST_CALL_TEST_PROC(core_check, t);
    }
    {
        const std::allocator<std::string> alloc;
        const OST from_iter(values.begin(), values.end(), alloc);
        BOOST_CALL_TEST_PROC(core_check, from_iter);
        const OST from_list(std::initializer_list<std::string>{VALUES_INIT}, alloc);
        BOOST_CALL_TEST_PROC(core_check, from_list);
        const OST from_range(std::from_range, values, alloc);
        BOOST_CALL_TEST_PROC(core_check, from_range);
        const OST alloc_only{alloc};
        BOOST_CALL_TEST_PROC(empty_check, alloc_only);
    }
    {
        const OST source{VALUES_INIT};
        const OST copied(source);
        BOOST_CALL_TEST_PROC(core_check, copied);
        BOOST_CHECK(source.find(source.size()) == source.end());
        if (source.find(source.size()) == source.end()) BOOST_CALL_TEST_PROC(core_check, source);
        const OST alloc_source{VALUES_INIT};
        const OST copied_alloc(alloc_source, std::allocator<std::string>{});
        BOOST_CALL_TEST_PROC(core_check, copied_alloc);
        BOOST_CHECK(alloc_source.find(alloc_source.size()) == alloc_source.end());
        if (alloc_source.find(alloc_source.size()) == alloc_source.end()) BOOST_CALL_TEST_PROC(core_check, alloc_source);
        OST moved_src{VALUES_INIT};
        const OST moved(std::move(moved_src));
        BOOST_CALL_TEST_PROC(core_check, moved);
        BOOST_CALL_TEST_PROC(empty_check, moved_src);
        OST moved_alloc_src{VALUES_INIT};
        const OST moved_alloc(std::move(moved_alloc_src), std::allocator<std::string>{});
        BOOST_CALL_TEST_PROC(core_check, moved_alloc);
        BOOST_CALL_TEST_PROC(empty_check, moved_alloc_src);
    }
    {
        const OST filled(3, std::string("same"));
        BOOST_CALL_TEST_PROC(contents_check, filled, std::vector<std::string>{"same", "same", "same"});
        const OST filled_alloc(3, std::string("same"), std::allocator<std::string>{});
        BOOST_CALL_TEST_PROC(contents_check, filled_alloc, std::vector<std::string>{"same", "same", "same"});
        const OST defaults(3);
        BOOST_CHECK_EQUAL(defaults.size(), 3);
        BOOST_CHECK_EQUAL(defaults.front(), "");
        BOOST_CHECK_EQUAL(defaults.back(), "");
        BOOST_CALL_TEST_PROC(OSTT::check_invariants, defaults);
        const OST defaults_alloc(3, std::allocator<std::string>{});
        BOOST_CHECK_EQUAL(defaults_alloc.size(), 3);
        BOOST_CALL_TEST_PROC(OSTT::check_invariants, defaults_alloc);
        const OST zero_filled(0, std::string("same"));
        BOOST_CALL_TEST_PROC(empty_check, zero_filled);
        const OST zero_defaults(0);
        BOOST_CALL_TEST_PROC(empty_check, zero_defaults);
    }
    {
        const std::vector<std::string> words(values.begin(), values.end());
        order_statistic_tree deduced(words.begin(), words.end());
        BOOST_CALL_TEST_PROC(core_check, deduced);
        order_statistic_tree deduced_range(std::from_range, words);
        BOOST_CALL_TEST_PROC(core_check, deduced_range);
    }
    {
        const std::list<std::string> xs{"a", "b", "c"};
        const std::list<std::string> empty_list;
        const OST from_iter(xs.begin(), xs.end());
        BOOST_CALL_TEST_PROC(contents_check, from_iter, std::vector<std::string>{"a", "b", "c"});
        const OST from_range(std::from_range, xs);
        BOOST_CALL_TEST_PROC(contents_check, from_range, std::vector<std::string>{"a", "b", "c"});
        const OST from_empty(empty_list.begin(), empty_list.end());
        BOOST_CALL_TEST_PROC(empty_check, from_empty);
    }
}

BOOST_AUTO_TEST_CASE(access_test) {
    {
        const OST t{VALUES_INIT};
        BOOST_CALL_TEST_PROC(core_check, t);
        auto it = t.find(1);
        auto previous = it++;
        BOOST_CHECK_EQUAL(*previous, "one");
        BOOST_CHECK_EQUAL(*it, "two");
        it = t.find(2);
        previous = it--;
        BOOST_CHECK_EQUAL(*previous, "two");
        BOOST_CHECK_EQUAL(*it, "one");
        BOOST_CHECK_EQUAL(t.traverse(stop_traverser{}, node_value_strategy{}), OSTT::root_value(t));
    }
    {
        OST::iterator default_it;
        OST::iterator other_default_it;
        BOOST_CHECK(default_it == other_default_it);
        OST::const_iterator default_cit;
        OST::const_iterator other_default_cit;
        BOOST_CHECK(default_cit == other_default_cit);
        OST t{"zero", "one"};
        default_it = t.begin();
        BOOST_CHECK(default_it == t.begin());
        BOOST_CHECK_EQUAL(*default_it, "zero");
        default_cit = t.cbegin();
        BOOST_CHECK(default_cit == t.cbegin());
        BOOST_CHECK_EQUAL(*default_cit, "zero");
    }
}

BOOST_AUTO_TEST_CASE(assignment_test) {
    OST t;
    t.assign(values.begin(), values.end());
    BOOST_CALL_TEST_PROC(core_check, t);
    t.assign_range(values);
    BOOST_CALL_TEST_PROC(core_check, t);
    BOOST_CALL_TEST_PROC(clear_check, t);

    const OST u{"zero", "one", "six", "seven", "eight", "nine"};
    t = u;
    BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"zero", "one", "six", "seven", "eight", "nine"});
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, u);
    {
        OST u2 = u;
        t = std::move(u2);
    }
    BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"zero", "one", "six", "seven", "eight", "nine"});

    t = {VALUES_INIT};
    BOOST_CALL_TEST_PROC(core_check, t);
    t.assign(3, std::string("same"));
    BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"same", "same", "same"});
    t.assign(std::initializer_list<std::string>{VALUES_INIT});
    BOOST_CALL_TEST_PROC(core_check, t);

    const std::list<std::string> xs{"a", "b", "c"};
    t.assign(xs.begin(), xs.end());
    BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"a", "b", "c"});
    t.assign_range(xs);
    BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"a", "b", "c"});
    BOOST_CALL_TEST_PROC(clear_check, t);
}

BOOST_AUTO_TEST_CASE(insert_test) {
    OST t;
    for (std::string_view value : values) t.emplace_back(value);
    BOOST_CALL_TEST_PROC(core_check, t);
    t.push_back("ten");
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(element_check, t, 10, "ten");
    t.push_back("eleven");
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(element_check, t, 10, "ten");
    BOOST_CALL_TEST_PROC(element_check, t, 11, "eleven");
    t.pop_back();
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(element_check, t, 10, "ten");
    t.pop_back();
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(core_check, t);
    t.push_front("negative one");
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(element_check, t, 0, "negative one");
    t.emplace_front("negative two");
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(element_check, t, 0, "negative two");
    BOOST_CALL_TEST_PROC(element_check, t, 1, "negative one");
    t.pop_front();
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(element_check, t, 0, "negative one");
    t.pop_front();
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(core_check, t);
    BOOST_CALL_TEST_PROC(clear_check, t);

    t = {"zero", "one", "six", "seven", "eight", "nine"};
    auto range_inserted = t.insert(2, values.begin() + 2, values.begin() + 6);
    BOOST_CHECK(range_inserted == t.find(2));
    BOOST_CHECK_EQUAL(*range_inserted, "two");
    BOOST_CALL_TEST_PROC(core_check, t);
    t = {"zero", "one", "six", "seven", "eight", "nine"};
    t.insert(2, "four");
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(element_check, t, 2, "four");
    t.insert(3, "five");
    BOOST_CALL_TEST_PROC(element_check, t, 3, "five");
    t.insert(t.find(2), "three");
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(element_check, t, 2, "three");
    t.insert(t.find(2), "two");
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(element_check, t, 2, "two");
    BOOST_CALL_TEST_PROC(core_check, t);
    BOOST_CHECK_EQUAL(t.traverse(stop_traverser{}, node_value_strategy{}), OSTT::root_value(t));
    BOOST_CHECK_EQUAL(t.traverse(stop_traverser{}, node_value_strategy{}, t.find(4)), "four");
    BOOST_CALL_TEST_PROC(clear_check, t);

    BOOST_CHECK_EQUAL(*t.emplace("zero"), "zero");
    BOOST_CHECK_EQUAL(*t.emplace_hint(t.cbegin(), "one"), "one");
    BOOST_CHECK_EQUAL(*t.insert(std::string("two")), "two");
    BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"zero", "one", "two"});
    t.clear();
    for (std::string_view value : values) t.emplace_back(value);
    auto inserted = t.emplace(0, "front");
    BOOST_CHECK_EQUAL(*inserted, "front");
    inserted = t.emplace_hint(t.cbegin(), 1, "second");
    BOOST_CHECK_EQUAL(*inserted, "second");
    OST::const_iterator pos = t.find(3);
    inserted = t.emplace(pos, "third");
    BOOST_CHECK_EQUAL(*inserted, "third");
    pos = t.find(4);
    inserted = t.emplace_hint(t.cbegin(), pos, "fourth");
    BOOST_CHECK_EQUAL(*inserted, "fourth");
    BOOST_CHECK_EQUAL(t[0], "front");
    BOOST_CHECK_EQUAL(t[1], "second");
    BOOST_CHECK_EQUAL(t[2], "zero");
    BOOST_CHECK_EQUAL(t[3], "third");
    BOOST_CHECK_EQUAL(t[4], "fourth");
    BOOST_CHECK_EQUAL(t[5], "one");
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);

    {
        OST moved{VALUES_INIT};
        std::string moved_front = "moved front";
        std::string moved_back = "moved back";
        moved.push_front(std::move(moved_front));
        moved.push_back(std::move(moved_back));
        BOOST_CHECK_EQUAL(moved.front(), "moved front");
        BOOST_CHECK_EQUAL(moved[moved.size() - 1], "moved back");
        moved.pop_front();
        moved.pop_back();
        BOOST_CALL_TEST_PROC(core_check, moved);
        const std::string copied = "copied";
        moved.insert(copied);
        BOOST_CHECK_EQUAL(moved[moved.size() - 1], "copied");
        moved.insert(0, copied);
        BOOST_CHECK_EQUAL(moved.front(), "copied");
        moved.insert(OST::const_iterator(moved.find(2)), std::string("rvalue"));
        BOOST_CHECK_EQUAL(moved[2], "rvalue");
    }

    const std::vector<std::string_view> tail{"ten", "eleven"};
    {
        OST ranked{VALUES_INIT};
        auto ranked_inserted = ranked.insert(2, tail.begin(), tail.end());
        BOOST_CHECK(ranked_inserted == ranked.find(2));
        BOOST_CHECK_EQUAL(*ranked_inserted, "ten");
        BOOST_CHECK_EQUAL(ranked[3], "eleven");
        BOOST_CALL_TEST_PROC(OSTT::check_invariants, ranked);
        ranked.erase(2);
        ranked.erase(2);
        ranked_inserted = ranked.insert(2, std::initializer_list<std::string>{"ten", "eleven"});
        BOOST_CHECK(ranked_inserted == ranked.find(2));
        BOOST_CHECK_EQUAL(*ranked_inserted, "ten");
        BOOST_CALL_TEST_PROC(OSTT::check_invariants, ranked);
        ranked.erase(2);
        ranked.erase(2);
        ranked_inserted = ranked.insert_range(2, tail);
        BOOST_CHECK(ranked_inserted == ranked.find(2));
        BOOST_CHECK_EQUAL(*ranked_inserted, "ten");
        BOOST_CHECK_EQUAL(ranked[3], "eleven");
        BOOST_CALL_TEST_PROC(OSTT::check_invariants, ranked);
        ranked.erase(2);
        ranked.erase(2);
        BOOST_CALL_TEST_PROC(core_check, ranked);

        ranked_inserted = ranked.insert(OST::const_iterator(ranked.find(2)), tail.begin(), tail.end());
        BOOST_CHECK(ranked_inserted == ranked.find(2));
        BOOST_CHECK_EQUAL(*ranked_inserted, "ten");
        BOOST_CALL_TEST_PROC(OSTT::check_invariants, ranked);
        ranked.erase(OST::const_iterator(ranked.find(2)));
        ranked.erase(OST::const_iterator(ranked.find(2)));
        ranked_inserted = ranked.insert(OST::const_iterator(ranked.find(2)), std::initializer_list<std::string>{"ten"});
        BOOST_CHECK(ranked_inserted == ranked.find(2));
        BOOST_CHECK_EQUAL(*ranked_inserted, "ten");
        BOOST_CALL_TEST_PROC(OSTT::check_invariants, ranked);
        ranked.erase(OST::const_iterator(ranked.find(2)));
        ranked_inserted = ranked.insert_range(OST::const_iterator(ranked.find(2)), tail);
        BOOST_CHECK(ranked_inserted == ranked.find(2));
        BOOST_CHECK_EQUAL(*ranked_inserted, "ten");
        ranked.erase(OST::const_iterator(ranked.find(2)));
        ranked.erase(OST::const_iterator(ranked.find(2)));
        ranked.prepend_range(std::vector<std::string_view>{"neg"});
        BOOST_CHECK_EQUAL(ranked.front(), "neg");
        ranked.pop_front();
        BOOST_CALL_TEST_PROC(core_check, ranked);
    }
    {
        OST appended{VALUES_INIT};
        auto appended_inserted = appended.insert(tail.begin(), tail.end());
        BOOST_CHECK(appended_inserted == appended.find(10));
        BOOST_CHECK_EQUAL(*appended_inserted, "ten");
        BOOST_CALL_TEST_PROC(contents_check, appended, std::vector<std::string>{
            "zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven"});
    }
    {
        OST appended{VALUES_INIT};
        auto appended_inserted = appended.insert(std::initializer_list<std::string>{"ten", "eleven"});
        BOOST_CHECK(appended_inserted == appended.find(10));
        BOOST_CHECK_EQUAL(*appended_inserted, "ten");
        BOOST_CHECK_EQUAL(appended.size(), 12);
        BOOST_CALL_TEST_PROC(contents_check, appended, std::vector<std::string>{
            "zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven"});
    }
    {
        OST appended{VALUES_INIT};
        auto appended_inserted = appended.insert_range(tail);
        BOOST_CHECK(appended_inserted == appended.find(10));
        BOOST_CHECK_EQUAL(*appended_inserted, "ten");
        BOOST_CALL_TEST_PROC(contents_check, appended, std::vector<std::string>{
            "zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven"});
    }
    {
        OST appended{VALUES_INIT};
        appended.append_range(std::vector<std::string_view>{"ten"});
        BOOST_CHECK_EQUAL(appended.size(), 11);
        BOOST_CALL_TEST_PROC(contents_check, appended, std::vector<std::string>{
            "zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten"});
    }
    {
        OST filled{"zero", "one", "two"};
        auto filled_inserted = filled.insert(1, 2, std::string("x"));
        BOOST_CHECK(filled_inserted == filled.find(1));
        BOOST_CHECK_EQUAL(*filled_inserted, "x");
        BOOST_CALL_TEST_PROC(contents_check, filled, std::vector<std::string>{"zero", "x", "x", "one", "two"});
        filled_inserted = filled.insert(OST::const_iterator(filled.find(1)), 2, std::string("y"));
        BOOST_CHECK_EQUAL(*filled_inserted, "y");
        BOOST_CALL_TEST_PROC(contents_check, filled, std::vector<std::string>{"zero", "y", "y", "x", "x", "one", "two"});
        filled.insert(filled.size(), 1, std::string("tail"));
        BOOST_CHECK_EQUAL(filled.back(), "tail");
        OST empty;
        filled_inserted = empty.insert(0, 2, std::string("same"));
        BOOST_CHECK(filled_inserted == empty.begin());
        BOOST_CALL_TEST_PROC(contents_check, empty, std::vector<std::string>{"same", "same"});
        filled_inserted = empty.insert(empty.cend(), 1, std::string("tail"));
        BOOST_CHECK(filled_inserted == empty.find(2));
        BOOST_CALL_TEST_PROC(contents_check, empty, std::vector<std::string>{"same", "same", "tail"});
    }
    {
        const std::list<std::string> xs{"a", "b", "c"};
        OST listed{"zero", "one"};
        auto listed_inserted = listed.insert(xs.begin(), xs.end());
        BOOST_CHECK(listed_inserted == listed.find(2));
        BOOST_CALL_TEST_PROC(contents_check, listed, std::vector<std::string>{"zero", "one", "a", "b", "c"});
        listed = {"zero", "one"};
        listed_inserted = listed.insert(1, xs.begin(), xs.end());
        BOOST_CHECK(listed_inserted == listed.find(1));
        BOOST_CALL_TEST_PROC(contents_check, listed, std::vector<std::string>{"zero", "a", "b", "c", "one"});
        listed = {"zero", "one"};
        listed_inserted = listed.insert(OST::const_iterator(listed.find(1)), xs.begin(), xs.end());
        BOOST_CHECK(listed_inserted == listed.find(1));
        BOOST_CALL_TEST_PROC(contents_check, listed, std::vector<std::string>{"zero", "a", "b", "c", "one"});
        listed = {"zero", "one"};
        listed_inserted = listed.insert_range(xs);
        BOOST_CHECK(listed_inserted == listed.find(2));
        BOOST_CALL_TEST_PROC(contents_check, listed, std::vector<std::string>{"zero", "one", "a", "b", "c"});
        listed = {"zero", "one"};
        listed.prepend_range(xs);
        BOOST_CALL_TEST_PROC(contents_check, listed, std::vector<std::string>{"a", "b", "c", "zero", "one"});
        listed = {"zero", "one"};
        listed.append_range(xs);
        BOOST_CALL_TEST_PROC(contents_check, listed, std::vector<std::string>{"zero", "one", "a", "b", "c"});
    }
}

BOOST_AUTO_TEST_CASE(erase_test) {
    {
        OST erased{VALUES_INIT};
        auto next = erased.erase();
        BOOST_CHECK(next == erased.end());
        BOOST_CHECK_EQUAL(erased.size(), 9);
        next = erased.erase(8);
        BOOST_CHECK(next == erased.end());
        next = erased.erase(4);
        BOOST_CHECK_EQUAL(*next, "five");
        BOOST_CALL_TEST_PROC(contents_check, erased,
            std::vector<std::string>{"zero", "one", "two", "three", "five", "six", "seven"});
        next = erased.erase(0);
        BOOST_CHECK(next == erased.begin());
        next = erased.erase(OST::const_iterator(erased.begin()));
        BOOST_CHECK(next == erased.begin());
        BOOST_CALL_TEST_PROC(OSTT::check_invariants, erased);
    }
    {
        OST erased{VALUES_INIT};
        auto next = erased.erase(OST::const_iterator(erased.find(1)), OST::const_iterator(erased.find(3)));
        BOOST_CHECK_EQUAL(*next, "three");
        BOOST_CALL_TEST_PROC(contents_check, erased, std::vector<std::string>{
            "zero", "three", "four", "five", "six", "seven", "eight", "nine"});
    }
    {
        OST t{VALUES_INIT};
        t.pop_back();
        BOOST_CHECK_EQUAL(t.back(), "eight");
        BOOST_CHECK_EQUAL(t.size(), 9);
        t.pop_front();
        BOOST_CHECK_EQUAL(t.front(), "one");
        BOOST_CHECK_EQUAL(t.size(), 8);
        BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    }
}

BOOST_AUTO_TEST_CASE(node_handle_test) {
    {
        OST nodes{VALUES_INIT};
        auto nh = nodes.extract();
        BOOST_CHECK(!nh.empty());
        BOOST_CHECK(bool(nh));
        BOOST_CHECK_EQUAL(nh.value(), "nine");
        BOOST_CHECK(nh.get_allocator() == std::allocator<std::string>{});
        BOOST_CHECK_EQUAL(nodes.size(), 9);
        auto node_ret = nodes.insert(std::move(nh));
        BOOST_CHECK(node_ret.inserted);
        BOOST_CHECK_EQUAL(*node_ret.position, "nine");
        BOOST_CHECK(nh.empty());
        BOOST_CALL_TEST_PROC(core_check, nodes);
        OST::node_type empty_node;
        BOOST_CHECK(empty_node.empty());
        node_ret = nodes.insert(std::move(empty_node));
        BOOST_CHECK(!node_ret.inserted);
        BOOST_CHECK(node_ret.position == nodes.end());
        auto ranked_empty = nodes.insert(1, std::move(empty_node));
        BOOST_CHECK(ranked_empty != nodes.end());
        BOOST_CHECK(ranked_empty == nodes.find(1));
        if (ranked_empty != nodes.end()) BOOST_CHECK_EQUAL(*ranked_empty, "one");
        BOOST_CHECK(empty_node.empty());
        auto pos = nodes.find(1);
        auto positioned_empty = nodes.insert(OST::const_iterator(pos), std::move(empty_node));
        BOOST_CHECK(positioned_empty != nodes.end());
        BOOST_CHECK(positioned_empty == pos);
        if (positioned_empty != nodes.end()) BOOST_CHECK_EQUAL(*positioned_empty, "one");
        BOOST_CHECK(empty_node.empty());
        BOOST_CALL_TEST_PROC(core_check, nodes);
        auto nh_a = nodes.extract(0);
        auto nh_b = nodes.extract(0);
        nh_a.swap(nh_b);
        BOOST_CHECK_EQUAL(nh_a.value(), "one");
        BOOST_CHECK_EQUAL(nh_b.value(), "zero");
        nh_a = std::move(nh_b);
        BOOST_CHECK_EQUAL(nh_a.value(), "zero");
        BOOST_CHECK(nh_b.empty());
        nodes.insert(0, std::move(nh_a));
        nh_b = nodes.extract();
        nodes.insert(std::move(nh_b));
        nodes.insert(1, "one");
        BOOST_CALL_TEST_PROC(core_check, nodes);
    }
    {
        OST nodes{VALUES_INIT};
        auto nh = nodes.extract(4);
        BOOST_CHECK_EQUAL(nh.value(), "four");
        auto inserted_node = nodes.insert(4, std::move(nh));
        BOOST_CHECK_EQUAL(*inserted_node, "four");
        BOOST_CALL_TEST_PROC(contents_check, nodes, std::vector<std::string>{values.begin(), values.end()});
        nh = nodes.extract(OST::const_iterator(nodes.find(5)));
        BOOST_CHECK_EQUAL(nh.value(), "five");
        inserted_node = nodes.insert(OST::const_iterator(nodes.find(5)), std::move(nh));
        BOOST_CHECK_EQUAL(*inserted_node, "five");
        BOOST_CALL_TEST_PROC(contents_check, nodes, std::vector<std::string>{values.begin(), values.end()});
    }
    {
        OST nodes{"zero", "one", "two"};
        auto nh = nodes.extract(0);
        OST::node_type other = nodes.extract(0);
        nh = std::move(other);
        BOOST_CHECK_EQUAL(nh.value(), "one");
        BOOST_CHECK(other.empty());
        nodes.insert(0, std::move(nh));
        BOOST_CALL_TEST_PROC(contents_check, nodes, std::vector<std::string>{"one", "two"});
    }
}

BOOST_AUTO_TEST_CASE(merge_split_test) {
    {
        OST merged{"zero", "one"};
        OST other{"two", "three"};
        merged.merge(other);
        BOOST_CALL_TEST_PROC(contents_check, merged, std::vector<std::string>{"zero", "one", "two", "three"});
        BOOST_CHECK(other.empty());
        BOOST_CHECK_EQUAL(other.size(), 0);
        OST ranked{"zero", "three"};
        OST mid{"one", "two"};
        ranked.merge(1, mid);
        BOOST_CALL_TEST_PROC(contents_check, ranked, std::vector<std::string>{"zero", "one", "two", "three"});
        BOOST_CHECK(mid.empty());
        BOOST_CHECK_EQUAL(mid.size(), 0);
        OST positioned{"zero", "three"};
        OST mid2{"one", "two"};
        positioned.merge(OST::const_iterator(positioned.find(1)), mid2);
        BOOST_CALL_TEST_PROC(contents_check, positioned, std::vector<std::string>{"zero", "one", "two", "three"});
        BOOST_CHECK(mid2.empty());
        BOOST_CHECK_EQUAL(mid2.size(), 0);
    }
    {
        OST split_src{VALUES_INIT};
        OST split_right = split_src.split(4);
        BOOST_CALL_TEST_PROC(contents_check, split_src, std::vector<std::string>{"zero", "one", "two", "three"});
        BOOST_CALL_TEST_PROC(contents_check, split_right, std::vector<std::string>{"five", "six", "seven", "eight", "nine"});
        OST split_src2{VALUES_INIT};
        OST split_right2 = split_src2.split(OST::const_iterator(split_src2.find(4)));
        BOOST_CALL_TEST_PROC(contents_check, split_src2, std::vector<std::string>{"zero", "one", "two", "three"});
        BOOST_CALL_TEST_PROC(contents_check, split_right2, std::vector<std::string>{"five", "six", "seven", "eight", "nine"});
    }
}

BOOST_AUTO_TEST_CASE(sequence_container_test) {
    {
        const OST a{"a", "b"};
        const OST b{"a", "b"};
        const OST c{"a", "c"};
        const OST d{"a"};
        const OST empty;
        BOOST_CHECK(a == b);
        BOOST_CHECK(a != c);
        BOOST_CHECK(a < c);
        BOOST_CHECK(c > a);
        BOOST_CHECK(d < a);
        BOOST_CHECK(a <= b);
        BOOST_CHECK(a >= b);
        BOOST_CHECK(empty < a);
        BOOST_CHECK(empty == OST{});
    }
    {
        OST a{"a", "b"};
        OST b{"x"};
        auto kept = a.begin();
        a.swap(b);
        BOOST_CHECK(kept == b.begin());
        BOOST_CALL_TEST_PROC(contents_check, a, std::vector<std::string>{"x"});
        BOOST_CALL_TEST_PROC(contents_check, b, std::vector<std::string>{"a", "b"});
        OST empty;
        a.swap(empty);
        BOOST_CALL_TEST_PROC(empty_check, a);
        BOOST_CALL_TEST_PROC(contents_check, empty, std::vector<std::string>{"x"});
        a.swap(a);
        BOOST_CALL_TEST_PROC(empty_check, a);
    }
    {
        OST t{"zero", "one"};
        t.prepend_range(std::vector<std::string>{"a"});
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"a", "zero", "one"});
        t = {"zero", "one"};
        t.prepend_range(std::vector<std::string>{"a", "b"});
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"a", "b", "zero", "one"});
        t = {"zero", "one"};
        t.prepend_range(std::vector<std::string>{"a", "b", "c"});
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"a", "b", "c", "zero", "one"});
        t = {"zero"};
        t.prepend_range(std::vector<std::string>{"a", "b", "c", "d"});
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"a", "b", "c", "d", "zero"});
        OST empty;
        empty.prepend_range(std::vector<std::string>{"only"});
        BOOST_CALL_TEST_PROC(contents_check, empty, std::vector<std::string>{"only"});
        empty.clear();
        empty.prepend_range(std::vector<std::string>{"a", "b"});
        BOOST_CALL_TEST_PROC(contents_check, empty, std::vector<std::string>{"a", "b"});
    }
    {
        OST t{"zero", "one"};
        auto inserted = t.insert_range(0, std::vector<std::string>{"a", "b", "c"});
        BOOST_CHECK(inserted == t.begin());
        BOOST_CHECK_EQUAL(*inserted, "a");
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"a", "b", "c", "zero", "one"});
    }
    {
        OST t{"zero", "one", "two", "three"};
        auto inserted = t.insert_range(OST::const_iterator(t.find(2)), std::vector<std::string>{"a", "b"});
        BOOST_CHECK(inserted == t.find(2));
        BOOST_CHECK_EQUAL(*inserted, "a");
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"zero", "one", "a", "b", "two", "three"});
    }
    {
        OST empty;
        auto inserted = empty.insert_range(std::vector<std::string>{"only"});
        BOOST_CHECK(inserted == empty.begin());
        BOOST_CHECK_EQUAL(*inserted, "only");
        BOOST_CALL_TEST_PROC(contents_check, empty, std::vector<std::string>{"only"});
    }
}
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(edge_tests)
BOOST_AUTO_TEST_CASE(edge_self_assignment_test) {
    {
        OST empty;
        empty = empty;
        BOOST_CALL_TEST_PROC(empty_check, empty);
        OST& empty_alias = empty;
        empty = empty_alias;
        BOOST_CALL_TEST_PROC(empty_check, empty);
    }
    {
        OST one{"only"};
        BOOST_CHECK(&(one = one) == &one);
        BOOST_CALL_TEST_PROC(contents_check, one, std::vector<std::string>{"only"});
        BOOST_CHECK_EQUAL(one.front(), "only");
        BOOST_CHECK_EQUAL(one.back(), "only");
    }
    {
        OST t{VALUES_INIT};
        BOOST_CHECK(&(t = t) == &t);
        BOOST_CALL_TEST_PROC(core_check, t);
        OST& alias = t;
        t = alias;
        BOOST_CALL_TEST_PROC(core_check, t);
        t.erase(OST::const_iterator(t.find(9)));
        t = t;
        BOOST_CHECK_EQUAL(t.size(), 9);
        BOOST_CHECK_EQUAL(t.back(), "eight");
        BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    }
    {
        OST t{VALUES_INIT};
        OST* self = &t;
        t = std::move(*self);
        BOOST_CHECK_EQUAL(t.empty(), t.size() == 0);
        BOOST_CHECK_EQUAL(t.begin() == t.end(), t.empty());
        if (!t.empty()) BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
        t = OST{"reused"};
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"reused"});
    }
    {
        OST t{VALUES_INIT};
        const OST source{VALUES_INIT};
        t = source;
        BOOST_CALL_TEST_PROC(core_check, t);
        BOOST_CALL_TEST_PROC(core_check, source);
        OST moved{VALUES_INIT};
        t = std::move(moved);
        BOOST_CALL_TEST_PROC(core_check, t);
        BOOST_CALL_TEST_PROC(empty_check, moved);
    }
}

BOOST_AUTO_TEST_CASE(edge_empty_test) {
    const std::vector<std::string> empty;
    {
        const OST from_iter(empty.begin(), empty.end());
        BOOST_CALL_TEST_PROC(empty_check, from_iter);
        const OST from_list(std::initializer_list<std::string>{});
        BOOST_CALL_TEST_PROC(empty_check, from_list);
        const OST from_range(std::from_range, empty);
        BOOST_CALL_TEST_PROC(empty_check, from_range);
    }
    {
        OST t{VALUES_INIT};
        t.assign(empty.begin(), empty.end());
        BOOST_CALL_TEST_PROC(empty_check, t);
        t = {VALUES_INIT};
        t.assign(0, "same");
        BOOST_CALL_TEST_PROC(empty_check, t);
        t = {VALUES_INIT};
        t.assign(std::initializer_list<std::string>{});
        BOOST_CALL_TEST_PROC(empty_check, t);
        t = {VALUES_INIT};
        t.assign_range(empty);
        BOOST_CALL_TEST_PROC(empty_check, t);
        t = {VALUES_INIT};
        t = std::initializer_list<std::string>{};
        BOOST_CALL_TEST_PROC(empty_check, t);
    }
    {
        OST t{VALUES_INIT};
        auto inserted = t.insert(empty.begin(), empty.end());
        BOOST_CHECK(inserted == t.end());
        BOOST_CALL_TEST_PROC(core_check, t);
        inserted = t.insert(0, empty.begin(), empty.end());
        BOOST_CHECK(inserted == t.begin());
        BOOST_CALL_TEST_PROC(core_check, t);
        inserted = t.insert(2, empty.begin(), empty.end());
        BOOST_CHECK(inserted == t.find(2));
        BOOST_CALL_TEST_PROC(core_check, t);
        inserted = t.insert(OST::const_iterator(t.find(2)), empty.begin(), empty.end());
        BOOST_CHECK(inserted == t.find(2));
        BOOST_CALL_TEST_PROC(core_check, t);
        inserted = t.insert_range(empty);
        BOOST_CHECK(inserted == t.end());
        BOOST_CALL_TEST_PROC(core_check, t);
        inserted = t.insert_range(2, empty);
        BOOST_CHECK(inserted == t.find(2));
        BOOST_CALL_TEST_PROC(core_check, t);
        inserted = t.insert_range(OST::const_iterator(t.find(2)), empty);
        BOOST_CHECK(inserted == t.find(2));
        BOOST_CALL_TEST_PROC(core_check, t);
        t.prepend_range(empty);
        BOOST_CALL_TEST_PROC(core_check, t);
        t.append_range(empty);
        BOOST_CALL_TEST_PROC(core_check, t);
        inserted = t.insert(1, 0, std::string("z"));
        BOOST_CHECK(inserted == t.find(1));
        auto pos = t.find(2);
        inserted = t.insert(pos, 0, std::string("z"));
        BOOST_CHECK(inserted == pos);
        BOOST_CALL_TEST_PROC(core_check, t);
    }
    {
        OST empty_tree;
        auto inserted = empty_tree.insert_range(empty);
        BOOST_CHECK(inserted == empty_tree.end());
        BOOST_CALL_TEST_PROC(empty_check, empty_tree);
        inserted = empty_tree.insert(empty.begin(), empty.end());
        BOOST_CHECK(inserted == empty_tree.end());
        BOOST_CALL_TEST_PROC(empty_check, empty_tree);
    }
    {
        const std::list<std::string> empty_list;
        const OST from_list(empty_list.begin(), empty_list.end());
        BOOST_CALL_TEST_PROC(empty_check, from_list);
        OST t{VALUES_INIT};
        t.assign(empty_list.begin(), empty_list.end());
        BOOST_CALL_TEST_PROC(empty_check, t);
        t = {VALUES_INIT};
        auto inserted = t.insert(empty_list.begin(), empty_list.end());
        BOOST_CHECK(inserted == t.end());
        BOOST_CALL_TEST_PROC(core_check, t);
        t.prepend_range(empty_list);
        t.append_range(empty_list);
        BOOST_CALL_TEST_PROC(core_check, t);
    }
    {
        OST t;
        t.clear();
        BOOST_CALL_TEST_PROC(empty_check, t);
        OST other;
        t.merge(other);
        BOOST_CALL_TEST_PROC(empty_check, t);
        BOOST_CALL_TEST_PROC(empty_check, other);
    }
}

BOOST_AUTO_TEST_CASE(edge_boundary_test) {
    {
        OST t{"only"};
        BOOST_CHECK_EQUAL(t.front(), "only");
        BOOST_CHECK_EQUAL(t.back(), "only");
        BOOST_CHECK_EQUAL(t[0], "only");
        BOOST_CHECK(t.upper_bound(0) == t.end());
        BOOST_CHECK(t.lower_bound(1) == t.end());
        auto it = t.end();
        BOOST_CHECK_EQUAL(*--it, "only");
        BOOST_CHECK(++it == t.end());
        BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    }
    {
        OST t{"only"};
        auto next = t.erase();
        BOOST_CHECK(next == t.end());
        BOOST_CALL_TEST_PROC(empty_check, t);
    }
    {
        OST t{"only"};
        t.pop_back();
        BOOST_CALL_TEST_PROC(empty_check, t);
        t.emplace_back("only");
        t.pop_front();
        BOOST_CALL_TEST_PROC(empty_check, t);
    }
    {
        OST t{"zero", "one"};
        auto nh = t.extract();
        BOOST_CHECK_EQUAL(nh.value(), "one");
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"zero"});
        t.insert(std::move(nh));
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"zero", "one"});
    }
    {
        OST t{"only"};
        auto nh = t.extract();
        BOOST_CHECK_EQUAL(nh.value(), "only");
        BOOST_CALL_TEST_PROC(empty_check, t);
        auto inserted = t.insert(std::move(nh));
        BOOST_CHECK(inserted.inserted);
        BOOST_CHECK_EQUAL(*inserted.position, "only");
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"only"});
    }
    {
        OST t{"only"};
        auto nh = t.extract(0);
        BOOST_CHECK_EQUAL(nh.value(), "only");
        BOOST_CALL_TEST_PROC(empty_check, t);
        t.insert(0, std::move(nh));
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"only"});
    }
    {
        OST t{"one"};
        t.insert(0, "zero");
        t.insert(t.size(), "two");
        t.insert(t.end(), "three");
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"zero", "one", "two", "three"});
        BOOST_CHECK_EQUAL(t.back(), "three");
        auto next = t.erase(0);
        BOOST_CHECK_EQUAL(*next, "one");
        next = t.erase(t.size() - 1);
        BOOST_CHECK(next == t.end());
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"one", "two"});
    }
    {
        OST t{VALUES_INIT};
        BOOST_CHECK(t.upper_bound(values.size() - 1) == t.end());
        BOOST_CHECK(t.lower_bound(values.size()) == t.end());
        BOOST_CHECK(t.find(values.size()) == t.end());
        auto it = t.end();
        BOOST_CHECK_EQUAL(*--it, "nine");
        auto noop = t.erase(t.begin(), t.begin());
        BOOST_CHECK(noop == t.begin());
        noop = t.erase(t.end(), t.end());
        BOOST_CHECK(noop == t.end());
        BOOST_CALL_TEST_PROC(core_check, t);
    }
}

BOOST_AUTO_TEST_CASE(edge_split_merge_test) {
    {
        OST t{VALUES_INIT};
        OST right = t.split(0);
        BOOST_CALL_TEST_PROC(empty_check, t);
        BOOST_CALL_TEST_PROC(contents_check, right, std::vector<std::string>{
            "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"});
    }
    {
        OST t{VALUES_INIT};
        OST right = t.split(t.size() - 1);
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{
            "zero", "one", "two", "three", "four", "five", "six", "seven", "eight"});
        BOOST_CALL_TEST_PROC(empty_check, right);
    }
    {
        OST t{"only"};
        OST right = t.split(OST::const_iterator(t.begin()));
        BOOST_CALL_TEST_PROC(empty_check, t);
        BOOST_CALL_TEST_PROC(empty_check, right);
    }
    {
        OST t{VALUES_INIT};
        OST right = t.split(t.begin());
        BOOST_CALL_TEST_PROC(empty_check, t);
        BOOST_CALL_TEST_PROC(contents_check, right, std::vector<std::string>{
            "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"});
    }
    {
        OST empty;
        OST other{"zero", "one"};
        empty.merge(other);
        BOOST_CALL_TEST_PROC(contents_check, empty, std::vector<std::string>{"zero", "one"});
        BOOST_CALL_TEST_PROC(empty_check, other);
    }
    {
        OST t{"zero", "one"};
        OST empty;
        t.merge(empty);
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"zero", "one"});
        BOOST_CALL_TEST_PROC(empty_check, empty);
        t.merge(0, empty);
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"zero", "one"});
        t.merge(t.size(), empty);
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"zero", "one"});
        t.merge(t.end(), empty);
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"zero", "one"});
    }
    {
        OST t{"one", "two"};
        OST prefix{"zero"};
        t.merge(0, prefix);
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"zero", "one", "two"});
        BOOST_CALL_TEST_PROC(empty_check, prefix);
        OST suffix{"three"};
        t.merge(t.size(), suffix);
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"zero", "one", "two", "three"});
        BOOST_CALL_TEST_PROC(empty_check, suffix);
        OST tail{"four"};
        t.merge(t.end(), tail);
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"zero", "one", "two", "three", "four"});
        BOOST_CALL_TEST_PROC(empty_check, tail);
    }
}

BOOST_AUTO_TEST_CASE(edge_range_erase_test) {
    {
        OST t{VALUES_INIT};
        auto next = t.erase(t.begin(), OST::const_iterator(t.find(2)));
        BOOST_CHECK_EQUAL(*next, "two");
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{
            "two", "three", "four", "five", "six", "seven", "eight", "nine"});
    }
    {
        OST t{VALUES_INIT};
        auto next = t.erase(OST::const_iterator(t.find(8)), t.end());
        BOOST_CHECK(next == t.end());
        BOOST_CHECK_EQUAL(t.size(), 8);
        BOOST_CHECK_EQUAL(t.back(), "seven");
        BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    }
    {
        OST t{VALUES_INIT};
        auto next = t.erase(t.begin(), t.end());
        BOOST_CHECK(next == t.end());
        BOOST_CALL_TEST_PROC(empty_check, t);
        t.emplace_back("again");
        BOOST_CALL_TEST_PROC(contents_check, t, std::vector<std::string>{"again"});
    }
    {
        OST t{"only"};
        auto next = t.erase(t.begin(), t.end());
        BOOST_CHECK(next == t.end());
        BOOST_CALL_TEST_PROC(empty_check, t);
    }
}
BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(allocator_tests)
BOOST_AUTO_TEST_CASE(allocator_sequence_test) {
    test::allocation_registry& tracking = test::fresh_registry();
    BOOST_CALL_TEST_PROC(sequence_ops_check<test::tracking_allocator<int>>, tracking);
    test::allocation_registry& poisoned = test::fresh_registry();
    BOOST_CALL_TEST_PROC(sequence_ops_check<test::poison_allocator<int>>, poisoned);
    test::allocation_registry& fancy = test::fresh_registry();
    BOOST_CALL_TEST_PROC(sequence_ops_check<test::fancy_allocator<int>>, fancy);
}

BOOST_AUTO_TEST_CASE(last_element_removal_test) {
    test::allocation_registry& registry = test::fresh_registry();
    using Tree = order_statistic_tree<int, test::tracking_allocator<int>>;
    for (int n = 1; n <= 32; ++n) {
        {
            Tree tree{test::tracking_allocator<int>(registry)};
            for (int i = 0; i < n; ++i) tree.push_back(i);
            for (int remaining = n; remaining > 0; --remaining) {
                std::vector<int> expected(remaining);
                for (int i = 0; i < remaining; ++i) expected[i] = i;
                BOOST_CALL_TEST_PROC(contents_check, tree, expected);
                if constexpr (std::is_pointer_v<typename Tree::node::pointer>) {
                    auto last = tree.end();
                    --last;
                    BOOST_CHECK_EQUAL(*last, tree.back());
                }
                if (remaining % 3 == 0) {
                    auto node = tree.extract();
                    BOOST_CHECK_EQUAL(node.value(), remaining - 1);
                } else if (remaining % 3 == 1) {
                    tree.erase(tree.size() - 1);
                } else {
                    tree.pop_back();
                }
            }
            BOOST_CALL_TEST_PROC(empty_check, tree);
            BOOST_CALL_TEST_PROC(clear_check, tree);
            tree.push_back(n);
            BOOST_CALL_TEST_PROC(contents_check, tree, std::vector<int>{n});
        }
        BOOST_CALL_TEST_PROC(registry_check, registry);
    }
}

BOOST_AUTO_TEST_CASE(assignment_allocator_test) {
    {
        test::allocation_registry& left = test::fresh_registry();
        test::allocation_registry& right = test::fresh_registry();
        using Tree = order_statistic_tree<int, test::tracking_allocator<int>>;
        {
            Tree a{test::tracking_allocator<int>(left)};
            a.push_back(1); a.push_back(2); a.push_back(3);
            Tree b{test::tracking_allocator<int>(right)};
            b.push_back(8); b.push_back(9);
            a = b;
            BOOST_CHECK(a.get_allocator().registry() == &left);
            BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{8, 9});
            BOOST_CALL_TEST_PROC(contents_check, b, std::vector<int>{8, 9});
            a = a;
            BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{8, 9});
            Tree empty{test::tracking_allocator<int>(left)};
            a.pop_back();
            a = empty;
            BOOST_CALL_TEST_PROC(empty_check, a);
            a.push_back(4);
            BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{4});
        }
        BOOST_CALL_TEST_PROC(registry_check, left);
        BOOST_CALL_TEST_PROC(registry_check, right);
    }
    {
        test::allocation_registry& left = test::fresh_registry();
        test::allocation_registry& right = test::fresh_registry();
        using Tree = order_statistic_tree<int, test::propagating_allocator<int>>;
        {
            Tree a{test::propagating_allocator<int>(left)};
            a.push_back(1); a.push_back(2); a.push_back(3);
            Tree b{test::propagating_allocator<int>(right)};
            b.push_back(4); b.push_back(5);
            a = b;
            BOOST_CHECK(a.get_allocator().registry() == &right);
            BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{4, 5});
            BOOST_CHECK(left.live.empty());
            BOOST_CHECK_EQUAL(left.mismatches, 0);
            a.push_back(6);
            BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{4, 5, 6});
            a = a;
            BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{4, 5, 6});

            Tree empty_dst{test::propagating_allocator<int>(left)};
            empty_dst = b;
            BOOST_CHECK(empty_dst.get_allocator().registry() == &right);
            BOOST_CALL_TEST_PROC(contents_check, empty_dst, std::vector<int>{4, 5});

            Tree empty_src{test::propagating_allocator<int>(left)};
            a = empty_src;
            BOOST_CHECK(a.get_allocator().registry() == &left);
            BOOST_CALL_TEST_PROC(empty_check, a);
        }
        BOOST_CALL_TEST_PROC(registry_check, left);
        BOOST_CALL_TEST_PROC(registry_check, right);
    }
    {
        test::allocation_registry& left = test::fresh_registry();
        test::allocation_registry& right = test::fresh_registry();
        using Tree = order_statistic_tree<int, test::tracking_allocator<int>>;
        {
            Tree a{test::tracking_allocator<int>(left)};
            a.push_back(1); a.push_back(2);
            Tree b{test::tracking_allocator<int>(right)};
            b.push_back(7); b.push_back(8); b.push_back(9);
            a = std::move(b);
            BOOST_CHECK(a.get_allocator().registry() == &left);
            BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{7, 8, 9});
        }
        BOOST_CALL_TEST_PROC(registry_check, left);
        BOOST_CALL_TEST_PROC(registry_check, right);
    }
    {
        test::allocation_registry& left = test::fresh_registry();
        test::allocation_registry& right = test::fresh_registry();
        using Tree = order_statistic_tree<int, test::propagating_allocator<int>>;
        {
            Tree a{test::propagating_allocator<int>(left)};
            a.push_back(1); a.push_back(2);
            Tree b{test::propagating_allocator<int>(right)};
            b.push_back(7); b.push_back(8); b.push_back(9);
            a = std::move(b);
            BOOST_CHECK(a.get_allocator().registry() == &right);
            BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{7, 8, 9});
            BOOST_CHECK_EQUAL(left.mismatches, 0);
            BOOST_CHECK_EQUAL(right.mismatches, 0);
        }
        BOOST_CALL_TEST_PROC(registry_check, left);
        BOOST_CALL_TEST_PROC(registry_check, right);
    }
    {
        test::allocation_registry& left = test::fresh_registry();
        test::allocation_registry& right = test::fresh_registry();
        using Tree = order_statistic_tree<int, test::propagating_allocator<int>>;
        {
            Tree a{test::propagating_allocator<int>(left)};
            a.push_back(1);
            Tree b{test::propagating_allocator<int>(right)};
            b.push_back(2); b.push_back(3);
            a.swap(b);
            BOOST_CHECK(a.get_allocator().registry() == &right);
            BOOST_CHECK(b.get_allocator().registry() == &left);
            BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{2, 3});
            BOOST_CALL_TEST_PROC(contents_check, b, std::vector<int>{1});
        }
        BOOST_CALL_TEST_PROC(registry_check, left);
        BOOST_CALL_TEST_PROC(registry_check, right);
    }
    {
        test::allocation_registry& source = test::fresh_registry();
        using Tree = order_statistic_tree<int, test::fresh_copy_allocator<int>>;
        test::allocation_registry* copied = nullptr;
        {
            Tree src{test::fresh_copy_allocator<int>(source)};
            src.push_back(1); src.push_back(2);
            Tree dst(src);
            copied = dst.get_allocator().registry();
            BOOST_CHECK(copied != &source);
            BOOST_CALL_TEST_PROC(contents_check, dst, std::vector<int>{1, 2});
            BOOST_CALL_TEST_PROC(contents_check, src, std::vector<int>{1, 2});
        }
        BOOST_CALL_TEST_PROC(registry_check, source);
        BOOST_CALL_TEST_PROC(registry_check, *copied);
    }
    {
        test::allocation_registry& registry = test::fresh_registry();
        using Tree = order_statistic_tree<int, test::fancy_allocator<int>>;
        {
            Tree a{test::fancy_allocator<int>(registry)};
            a.push_back(1); a.push_back(2); a.push_front(0);
            BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{0, 1, 2});
            a.pop_back();
            a.erase(0);
            BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{1});
            Tree b{test::fancy_allocator<int>(registry)};
            b.push_back(4); b.push_back(5);
            a = b;
            BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{4, 5});
            a = a;
            BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{4, 5});
            Tree c(a);
            BOOST_CALL_TEST_PROC(contents_check, c, std::vector<int>{4, 5});
            BOOST_CALL_TEST_PROC(clear_check, a);
            a.push_back(9);
            BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{9});
        }
        BOOST_CALL_TEST_PROC(registry_check, registry);
    }
}

BOOST_AUTO_TEST_CASE(front_insertion_test) {
    test::allocation_registry& registry = test::fresh_registry();
    using Tree = order_statistic_tree<NoDefault, test::tracking_allocator<NoDefault>>;
    {
        Tree tree{test::tracking_allocator<NoDefault>(registry)};
        tree.emplace_back(1);
        tree.emplace_front(2);
        tree.push_front(NoDefault(3));
        BOOST_CALL_TEST_PROC(contents_check, tree, std::vector<NoDefault>{NoDefault(3), NoDefault(2), NoDefault(1)});
    }
    BOOST_CALL_TEST_PROC(registry_check, registry);
}

BOOST_AUTO_TEST_CASE(throwing_insertion_test) {
    auto check_insertion = [](auto&& insert) {
        test::allocation_registry& registry = test::fresh_registry();
        using Tree = order_statistic_tree<Boom, test::tracking_allocator<Boom>>;
        {
            Tree tree{test::tracking_allocator<Boom>(registry)};
            tree.emplace_back(1);
            tree.emplace_back(2);
            tree.emplace_back(3);
            const std::size_t live_before = registry.live.size();
            Boom value{9};
            arm_throw(1);
            BOOST_CHECK_THROW(insert(tree, value), std::runtime_error);
            disarm_throw();
            BOOST_CALL_TEST_PROC(contents_check, tree, std::vector<Boom>{Boom{1}, Boom{2}, Boom{3}});
            BOOST_CHECK_EQUAL(registry.live.size(), live_before);
            BOOST_CHECK_EQUAL(registry.mismatches, 0);
        }
        BOOST_CALL_TEST_PROC(registry_check, registry);
    };

    check_insertion([](auto& tree, const Boom& value) { tree.push_back(value); });
    check_insertion([](auto& tree, const Boom& value) { tree.push_front(value); });
    check_insertion([](auto& tree, const Boom& value) { tree.emplace(1, value); });
    check_insertion([](auto& tree, const Boom& value) { tree.emplace(tree.begin(), value); });
    check_insertion([](auto& tree, const Boom& value) { tree.emplace(tree.size(), value); });
}

BOOST_AUTO_TEST_CASE(throwing_construction_and_assignment_test) {
    {
        test::allocation_registry& registry = test::fresh_registry();
        using Tree = order_statistic_tree<Boom, test::tracking_allocator<Boom>>;
        std::vector<Boom> values;
        values.emplace_back(1); values.emplace_back(2); values.emplace_back(3); values.emplace_back(4);
        for (int nth : {1, 2, 3, 4}) {
            arm_throw(nth);
            BOOST_CHECK_THROW(Tree(values.begin(), values.end(), test::tracking_allocator<Boom>(registry)), std::runtime_error);
            disarm_throw();
            BOOST_CALL_TEST_PROC(registry_check, registry);
        }
        std::list<Boom> listed;
        listed.emplace_back(1); listed.emplace_back(2); listed.emplace_back(3);
        arm_throw(2);
        BOOST_CHECK_THROW(Tree(listed.begin(), listed.end(), test::tracking_allocator<Boom>(registry)), std::runtime_error);
        disarm_throw();
        BOOST_CALL_TEST_PROC(registry_check, registry);

        arm_throw(2);
        BOOST_CHECK_THROW(Tree(3, Boom{5}, test::tracking_allocator<Boom>(registry)), std::runtime_error);
        disarm_throw();
        BOOST_CALL_TEST_PROC(registry_check, registry);
    }
    {
        test::allocation_registry& registry = test::fresh_registry();
        using Tree = order_statistic_tree<Boom, test::tracking_allocator<Boom>>;
        {
            Tree src{test::tracking_allocator<Boom>(registry)};
            src.emplace_back(1); src.emplace_back(2); src.emplace_back(3);
            const std::size_t live_before = registry.live.size();
            arm_throw(2);
            BOOST_CHECK_THROW(Tree dst(src), std::runtime_error);
            disarm_throw();
            BOOST_CALL_TEST_PROC(contents_check, src, std::vector<Boom>{Boom{1}, Boom{2}, Boom{3}});
            BOOST_CHECK_EQUAL(registry.live.size(), live_before);
        }
        BOOST_CALL_TEST_PROC(registry_check, registry);
    }
    {
        test::allocation_registry& registry = test::fresh_registry();
        using Tree = order_statistic_tree<Boom, test::tracking_allocator<Boom>>;
        {
            Tree dst{test::tracking_allocator<Boom>(registry)};
            dst.emplace_back(8); dst.emplace_back(9);
            Tree src{test::tracking_allocator<Boom>(registry)};
            src.emplace_back(1); src.emplace_back(2); src.emplace_back(3);
            arm_throw(2);
            BOOST_CHECK_THROW(dst = src, std::runtime_error);
            disarm_throw();
            BOOST_CALL_TEST_PROC(contents_check, dst, std::vector<Boom>{Boom{8}, Boom{9}});
            BOOST_CALL_TEST_PROC(contents_check, src, std::vector<Boom>{Boom{1}, Boom{2}, Boom{3}});
        }
        BOOST_CALL_TEST_PROC(registry_check, registry);
    }
    {
        test::allocation_registry& left = test::fresh_registry();
        test::allocation_registry& right = test::fresh_registry();
        using Tree = order_statistic_tree<Boom, test::propagating_allocator<Boom>>;
        {
            Tree dst{test::propagating_allocator<Boom>(left)};
            dst.emplace_back(1); dst.emplace_back(2); dst.emplace_back(3);
            Tree src{test::propagating_allocator<Boom>(right)};
            src.emplace_back(4); src.emplace_back(5);
            arm_throw(1);
            BOOST_CHECK_THROW(dst = src, std::runtime_error);
            disarm_throw();
            BOOST_CHECK(dst.get_allocator().registry() == &left);
            BOOST_CALL_TEST_PROC(contents_check, dst, std::vector<Boom>{Boom{1}, Boom{2}, Boom{3}});
            BOOST_CHECK_EQUAL(left.mismatches, 0);
            BOOST_CHECK_EQUAL(right.mismatches, 0);
        }
        BOOST_CALL_TEST_PROC(registry_check, left);
        BOOST_CALL_TEST_PROC(registry_check, right);
    }
    {
        test::allocation_registry& registry = test::fresh_registry();
        using Tree = order_statistic_tree<Boom, test::tracking_allocator<Boom>>;
        {
            Tree tree{test::tracking_allocator<Boom>(registry)};
            tree.emplace_back(1); tree.emplace_back(2);
            std::vector<Boom> values;
            values.emplace_back(3); values.emplace_back(4); values.emplace_back(5);
            const std::size_t live_before = registry.live.size();
            arm_throw(2);
            BOOST_CHECK_THROW(tree.assign_range(values), std::runtime_error);
            disarm_throw();
            BOOST_CALL_TEST_PROC(contents_check, tree, std::vector<Boom>{Boom{1}, Boom{2}});
            BOOST_CHECK_EQUAL(registry.live.size(), live_before);

            arm_throw(2);
            BOOST_CHECK_THROW(tree.insert_range(1, values), std::runtime_error);
            disarm_throw();
            BOOST_CALL_TEST_PROC(contents_check, tree, std::vector<Boom>{Boom{1}, Boom{2}});
            BOOST_CHECK_EQUAL(registry.live.size(), live_before);
        }
        BOOST_CALL_TEST_PROC(registry_check, registry);
    }
}

BOOST_AUTO_TEST_CASE(allocation_failure_test) {
    test::allocation_registry& registry = test::fresh_registry();
    using Tree = order_statistic_tree<int, test::tracking_allocator<int>>;
    registry.allocation_limit = 0;
    BOOST_CHECK_THROW(Tree(test::tracking_allocator<int>(registry)), std::bad_alloc);
    BOOST_CALL_TEST_PROC(registry_check, registry);

    registry.allocation_limit = std::numeric_limits<std::size_t>::max();
    {
        Tree tree{test::tracking_allocator<int>(registry)};
        tree.push_back(1);
        tree.push_back(2);
        const std::size_t live_before = registry.live.size();
        registry.allocation_limit = registry.allocations;
        BOOST_CHECK_THROW(tree.push_back(3), std::bad_alloc);
        BOOST_CHECK_THROW(tree.push_front(0), std::bad_alloc);
        BOOST_CHECK_THROW(tree.emplace(1, 9), std::bad_alloc);
        BOOST_CALL_TEST_PROC(contents_check, tree, std::vector<int>{1, 2});
        BOOST_CHECK_EQUAL(registry.live.size(), live_before);
        registry.allocation_limit = std::numeric_limits<std::size_t>::max();
        tree.push_back(3);
        BOOST_CALL_TEST_PROC(contents_check, tree, std::vector<int>{1, 2, 3});
    }
    BOOST_CALL_TEST_PROC(registry_check, registry);
}

BOOST_AUTO_TEST_CASE(node_handle_and_merge_test) {
    test::allocation_registry& registry = test::fresh_registry();
    using Tree = order_statistic_tree<int, test::tracking_allocator<int>>;
    {
        Tree a{test::tracking_allocator<int>(registry)};
        a.push_back(1); a.push_back(2); a.push_back(3);
        Tree b{test::tracking_allocator<int>(registry)};
        auto node = a.extract();
        BOOST_CHECK_EQUAL(node.value(), 3);
        BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{1, 2});
        b.insert(std::move(node));
        BOOST_CALL_TEST_PROC(contents_check, b, std::vector<int>{3});
        BOOST_CHECK(node.empty());

        Tree c{test::tracking_allocator<int>(registry)};
        c.push_back(4); c.push_back(5);
        a.merge(c);
        BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{1, 2, 4, 5});
        BOOST_CALL_TEST_PROC(empty_check, c);

        Tree d = a.split(2);
        BOOST_CALL_TEST_PROC(contents_check, a, std::vector<int>{1, 2});
        BOOST_CALL_TEST_PROC(contents_check, d, std::vector<int>{5});
        BOOST_CHECK(a.get_allocator() == d.get_allocator());
    }
    BOOST_CALL_TEST_PROC(registry_check, registry);
}

BOOST_AUTO_TEST_CASE(always_equal_allocator_test) {
    using Alloc = test::always_equal_allocator<std::string>;
    using Tree = order_statistic_tree<std::string, Alloc>;
    {
        Tree a;
        a.push_back("a");
        a.push_back("b");
        Tree b;
        b.push_back("c");
        BOOST_CHECK(a.get_allocator() == b.get_allocator());
        a = std::move(b);
        BOOST_CALL_TEST_PROC(contents_check, a, std::vector<std::string>{"c"});
        a.swap(b);
        BOOST_CALL_TEST_PROC(empty_check, a);
        BOOST_CALL_TEST_PROC(contents_check, b, std::vector<std::string>{"c"});
    }
    BOOST_CALL_TEST_PROC(registry_check, *Alloc{}.registry());
}
BOOST_AUTO_TEST_SUITE_END()
