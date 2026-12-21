#define BOOST_TEST_MODULE containers/order_statistic_tree.hpp
#include <common.hpp>
#include <containers/order_statistic_tree.hpp>
#include <string>
#include <array>
#include <string_view>
#include <vector>
#include <unordered_set>
#include <random>
#include <algorithm>
#include <utility>

using namespace utils;

using OST = order_statistic_tree<std::string>;
#define VALUES_INIT {"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"}
static constexpr std::array<std::string_view, 10> values VALUES_INIT;

namespace utils::detail::test {
    struct order_statistic_tree {
        template <typename T, typename Allocator>
        static auto root(const utils::order_statistic_tree<T, Allocator>& tree) noexcept { return tree.root_; }
        template <typename T, typename Allocator>
        static auto sentinel(const utils::order_statistic_tree<T, Allocator>& tree) noexcept { return tree.end_; }
    };
}

template <typename T>
static std::string node_label(const T& value) {
    if constexpr (std::is_same_v<std::remove_cvref_t<T>, std::string>) return value;
    else return std::to_string(value);
}

template <typename T, typename Allocator>
static bool check_invariants(const order_statistic_tree<T, Allocator>& tree, const std::vector<T>& expected) {
    using tree_type = order_statistic_tree<T, Allocator>;
    using node_pointer = typename tree_type::node::pointer;
    const node_pointer root = detail::test::order_statistic_tree::root(tree);
    const node_pointer end = detail::test::order_statistic_tree::sentinel(tree);
    BOOST_REQUIRE(root != nullptr);
    BOOST_REQUIRE(end != nullptr);

    bool failed = false;
    std::unordered_set<const typename tree_type::node*> seen;
    auto height = [&](auto&& self, node_pointer nd, int depth) -> int {
        if (!nd || depth > 64) return 0;
        return 1 + std::max(self(self, nd->left, depth + 1), self(self, nd->right, depth + 1));
    };
    auto node_count = [&](auto&& self, node_pointer nd, int depth) -> std::size_t {
        if (!nd || depth > 64) return 0;
        return 1 + self(self, nd->left, depth + 1) + self(self, nd->right, depth + 1);
    };
    auto name = [&](node_pointer nd) -> std::string {
        if (nd == end) return "sentinel";
        return node_label(nd->get_value());
    };
    auto walk = [&](auto&& self, node_pointer nd, node_pointer parent, bool is_root, int depth) -> void {
        if (!nd || depth > 64 || failed) return;
        if (!seen.insert(nd).second) {
            BOOST_ERROR("cycle or duplicate node at " << name(nd));
            failed = true;
            return;
        }
        if (!is_root && nd->parent != parent) {
            BOOST_ERROR("parent mismatch at " << name(nd));
            failed = true;
        }
        const int left_height = height(height, nd->left, depth + 1);
        const int right_height = height(height, nd->right, depth + 1);
        const int actual_balance = right_height - left_height;
        BOOST_CHECK_MESSAGE(actual_balance >= -1 && actual_balance <= 1,
            "AVL height broken at " << name(nd) << " balance " << actual_balance);
        BOOST_CHECK_MESSAGE(nd->balance == actual_balance,
            "stored balance mismatch at " << name(nd)
            << " stored=" << static_cast<int>(nd->balance) << " actual=" << actual_balance);
        if (actual_balance < -1 || actual_balance > 1 || nd->balance != actual_balance) failed = true;
        const std::size_t left_nodes = node_count(node_count, nd->left, depth + 1);
        BOOST_CHECK_MESSAGE(nd->left_size == left_nodes,
            "left_size mismatch at " << name(nd)
            << " stored=" << nd->left_size << " actual=" << left_nodes);
        if (nd->left_size != left_nodes) failed = true;
        self(self, nd->left, nd, false, depth + 1);
        self(self, nd->right, nd, false, depth + 1);
    };
    walk(walk, root, nullptr, true, 0);
    if (failed) return false;

    BOOST_CHECK_MESSAGE(seen.contains(end), "sentinel is not reachable");
    BOOST_CHECK_MESSAGE(end->right == nullptr, "sentinel has a right child");
    if (!seen.contains(end) || end->right != nullptr) return false;
    if (end != root && (end->parent == nullptr || end->parent->right != end)) {
        BOOST_ERROR("sentinel is not the right child of its parent");
        return false;
    }

    std::vector<T> inorder;
    auto collect = [&](auto&& self, node_pointer nd, int depth) -> void {
        if (!nd || depth > 64) return;
        self(self, nd->left, depth + 1);
        if (nd != end) inorder.push_back(nd->get_value());
        self(self, nd->right, depth + 1);
    };
    collect(collect, root, 0);
    BOOST_CHECK_EQUAL_COLLECTIONS(inorder.begin(), inorder.end(), expected.begin(), expected.end());
    if (inorder != expected) return false;

    BOOST_CHECK_EQUAL(tree.size(), expected.size());
    BOOST_CHECK_EQUAL(tree.empty(), expected.empty());
    BOOST_CHECK_EQUAL(tree.begin() == tree.end(), expected.empty());
    if (tree.size() != expected.size() || tree.empty() != expected.empty()) return false;
    if (expected.empty()) {
        BOOST_CHECK(root == end);
        BOOST_CHECK(end->left == nullptr);
        return root == end && end->left == nullptr;
    }

    std::vector<T> iterated;
    std::size_t guard = 0;
    for (auto it = tree.begin(); it != tree.end() && guard <= expected.size(); ++it, ++guard)
        iterated.push_back(*it);
    BOOST_CHECK_MESSAGE(guard <= expected.size(), "iterator did not reach end");
    BOOST_CHECK_EQUAL_COLLECTIONS(iterated.begin(), iterated.end(), expected.begin(), expected.end());
    if (guard > expected.size() || iterated != expected) return false;

    std::vector<T> reversed;
    guard = 0;
    for (auto it = tree.rbegin(); it != tree.rend() && guard <= expected.size(); ++it, ++guard)
        reversed.push_back(*it);
    std::vector<T> expected_reversed(expected.rbegin(), expected.rend());
    BOOST_CHECK_MESSAGE(guard <= expected.size(), "reverse iterator did not reach rend");
    BOOST_CHECK_EQUAL_COLLECTIONS(reversed.begin(), reversed.end(), expected_reversed.begin(), expected_reversed.end());
    if (guard > expected.size() || reversed != expected_reversed) return false;

    BOOST_CHECK_EQUAL(tree.front(), expected.front());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        BOOST_CHECK_EQUAL(tree[i], expected[i]);
        BOOST_CHECK_EQUAL(tree.at(i), expected[i]);
        BOOST_REQUIRE(tree.lookup(i).has_value());
        BOOST_CHECK_EQUAL(*tree.lookup(i), expected[i]);
        BOOST_CHECK_EQUAL(*tree.find(i), expected[i]);
        BOOST_CHECK_EQUAL(*tree.lower_bound(i), expected[i]);
        BOOST_CHECK_EQUAL(tree.count(i), 1);
        BOOST_CHECK(tree.contains(i));
        if (i + 1 == expected.size()) BOOST_CHECK(tree.upper_bound(i) == tree.end());
        else BOOST_CHECK_EQUAL(*tree.upper_bound(i), expected[i + 1]);
        const auto [lo, hi] = tree.equal_range(i);
        BOOST_CHECK_EQUAL_COLLECTIONS(lo, hi, expected.begin() + static_cast<std::ptrdiff_t>(i),
            expected.begin() + static_cast<std::ptrdiff_t>(i + 1));
    }
    BOOST_CHECK_EQUAL(tree.count(expected.size()), 0);
    BOOST_CHECK(!tree.contains(expected.size()));
    BOOST_CHECK(!tree.lookup(expected.size()).has_value());
    BOOST_CHECK(tree.find(expected.size()) == tree.end());
    return true;
}

static void basic_test_empty_check(const OST& t, bool empty = true) {
    BOOST_CHECK_EQUAL(t.empty(), empty);
    BOOST_CHECK_EQUAL(t.size() == 0, empty);
    BOOST_CHECK_EQUAL(t.begin() == t.end(), empty);
    if (empty) BOOST_CHECK_THROW(t.at(0), std::out_of_range);
    BOOST_CHECK_EQUAL(t.lookup(0).has_value(), !empty);
    if (empty) BOOST_CHECK(check_invariants(t, {}));
}
static void basic_test_element_check(const OST& t, std::size_t i, std::string_view value) {
    BOOST_CHECK_EQUAL(t[i], value);
    BOOST_CHECK_EQUAL(t.at(i), value);
    BOOST_CHECK_EQUAL(*t.lookup(i), value);
    BOOST_CHECK_EQUAL(*t.find(i), value);
    BOOST_CHECK_EQUAL(*t.lower_bound(i), value);
}
static std::vector<std::string> expected_values() {
    std::vector<std::string> expected;
    for (auto value : values) expected.emplace_back(value);
    return expected;
}
static void basic_test_core(const OST& t) {
    BOOST_CALL_TEST_PROC(basic_test_empty_check, t, false);
    BOOST_CHECK_EQUAL(t.size(), values.size());
    for (std::size_t i = 0; i < values.size(); ++i) {
        BOOST_CALL_TEST_PROC(basic_test_element_check, t, i, values[i]);
        if (i + 1 != values.size()) BOOST_CHECK_EQUAL(*t.upper_bound(i), values[i + 1]);
        BOOST_CHECK_EQUAL_COLLECTIONS(t.equal_range(i).first, t.equal_range(i).second,
            values.begin() + i, values.begin() + i + 1);
    }
    BOOST_CHECK_EQUAL_COLLECTIONS(t.begin(), t.end(), values.begin(), values.end());
    std::vector<std::string> reversed(values.rbegin(), values.rend());
    BOOST_CHECK_EQUAL_COLLECTIONS(t.rbegin(), t.rend(), reversed.begin(), reversed.end());
    BOOST_CHECK(check_invariants(t, expected_values()));
}
static void basic_test_clear(OST& t) {
    t.clear();
    BOOST_CALL_TEST_PROC(basic_test_empty_check, t);
}
BOOST_AUTO_TEST_CASE(basic_test) {
    {
        OST t(values.begin(), values.end());
        BOOST_CALL_TEST_PROC(basic_test_core, t);
        OST moved(std::move(t));
        BOOST_CALL_TEST_PROC(basic_test_core, moved);
        BOOST_CHECK(check_invariants(t, {}));
    }
    {
        OST t VALUES_INIT;
        BOOST_CALL_TEST_PROC(basic_test_core, t);
        t = VALUES_INIT;
        BOOST_CALL_TEST_PROC(basic_test_core, t);
    }
    {
        OST t(std::from_range, values);
        BOOST_CALL_TEST_PROC(basic_test_core, t);
    }
    OST t;
    BOOST_CALL_TEST_PROC(basic_test_empty_check, t)

    t.assign(values.begin(), values.end());
    BOOST_CALL_TEST_PROC(basic_test_core, t);
    t.assign(3, "repeat");
    BOOST_CHECK(check_invariants(t, {"repeat", "repeat", "repeat"}));
    t.assign_range(values);
    BOOST_CALL_TEST_PROC(basic_test_core, t);
    BOOST_CALL_TEST_PROC(basic_test_clear, t);

    std::vector<std::string> expected;
    for (std::string_view value : values) {
        t.emplace_back(value);
        expected.emplace_back(value);
        BOOST_CHECK(check_invariants(t, expected));
    }
    BOOST_CALL_TEST_PROC(basic_test_core, t);
    t.push_back("ten");
    expected.emplace_back("ten");
    BOOST_CHECK(check_invariants(t, expected));
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 10, "ten");
    t.push_back("eleven");
    expected.emplace_back("eleven");
    BOOST_CHECK(check_invariants(t, expected));
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 10, "ten");
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 11, "eleven");
    t.pop_back();
    expected.pop_back();
    BOOST_CHECK(check_invariants(t, expected));
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 10, "ten");
    t.pop_back();
    expected.pop_back();
    BOOST_CHECK(check_invariants(t, expected));
    BOOST_CALL_TEST_PROC(basic_test_core, t);
    t.push_front("negative one");
    expected.insert(expected.begin(), "negative one");
    BOOST_CHECK(check_invariants(t, expected));
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 0, "negative one");
    t.emplace_front("negative two");
    expected.insert(expected.begin(), "negative two");
    BOOST_CHECK(check_invariants(t, expected));
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 0, "negative two");
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 1, "negative one");
    t.pop_front();
    expected.erase(expected.begin());
    BOOST_CHECK(check_invariants(t, expected));
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 0, "negative one");
    t.pop_front();
    expected.erase(expected.begin());
    BOOST_CHECK(check_invariants(t, expected));
    BOOST_CALL_TEST_PROC(basic_test_core, t);

    auto node = t.extract();
    BOOST_CHECK_EQUAL(node.value(), "nine");
    expected.pop_back();
    BOOST_CHECK(check_invariants(t, expected));
    t.insert(std::move(node));
    expected.emplace_back("nine");
    BOOST_CHECK(check_invariants(t, expected));

    auto it = t.begin();
    auto previous = it++;
    BOOST_CHECK_EQUAL(*previous, "zero");
    BOOST_CHECK_EQUAL(*it, "one");
    BOOST_CHECK_EQUAL(*t.begin(), "zero");
    auto back_it = t.end();
    auto last = back_it--;
    BOOST_CHECK(last == t.end());
    BOOST_CHECK(back_it != t.end());
    if (back_it != t.end()) BOOST_CHECK_EQUAL(*back_it, "nine");

    BOOST_CALL_TEST_PROC(basic_test_clear, t);
}

BOOST_AUTO_TEST_CASE(pop_back_last_element) {
    order_statistic_tree<int> tree;
    tree.push_back(1);
    tree.pop_back();
    BOOST_CHECK(check_invariants(tree, {}));
}

BOOST_AUTO_TEST_CASE(pop_front_last_element) {
    order_statistic_tree<int> tree;
    tree.push_back(1);
    tree.push_back(2);
    tree.pop_front();
    BOOST_CHECK(check_invariants(tree, {2}));
    tree.pop_front();
    BOOST_CHECK(check_invariants(tree, {}));
}

BOOST_AUTO_TEST_CASE(push_front_on_empty) {
    order_statistic_tree<int> tree;
    tree.push_front(1);
    BOOST_CHECK(check_invariants(tree, {1}));
    tree.push_front(0);
    BOOST_CHECK(check_invariants(tree, {0, 1}));
}

BOOST_AUTO_TEST_CASE(push_back_then_pop_back) {
    order_statistic_tree<int> tree;
    std::vector<int> expected;
    for (int i = 0; i < 32; ++i) {
        BOOST_TEST_CONTEXT("push_back " << i) {
            tree.push_back(i);
            expected.push_back(i);
            if (!check_invariants(tree, expected)) break;
        }
    }
    while (!expected.empty()) {
        BOOST_TEST_CONTEXT("pop_back from size " << expected.size() << " back " << expected.back()) {
            tree.pop_back();
            expected.pop_back();
            if (!check_invariants(tree, expected)) break;
        }
    }
}

BOOST_AUTO_TEST_CASE(back_returns_last_element) {
    OST t(values.begin(), values.end());
    BOOST_CHECK_EQUAL(t.back(), "nine");
}

BOOST_AUTO_TEST_CASE(randomized_test) {
    constexpr std::uint32_t seed = 0x05u;
    std::mt19937 rng(seed);
    BOOST_TEST_MESSAGE("Seed: " << seed);
    std::uniform_int_distribution<int> op_dist(0, 4);
    std::uniform_int_distribution<int> value_dist(0, 1000);
    for (int trial = 0; trial < 8; ++trial) {
        BOOST_TEST_CONTEXT("trial " << trial) {
            order_statistic_tree<int> tree;
            std::vector<int> expected;
            for (int step = 0; step < 80; ++step) {
                BOOST_TEST_CONTEXT("step " << step << " size " << expected.size()) {
                    const int op = expected.empty() ? op_dist(rng) % 3 : op_dist(rng);
                    if (op == 0 || (op < 3 && expected.size() >= 40)) {
                        const int value = value_dist(rng);
                        tree.push_back(value);
                        expected.push_back(value);
                    } else if (op == 1) {
                        const int value = value_dist(rng);
                        tree.push_front(value);
                        expected.insert(expected.begin(), value);
                    } else if (op == 2) {
                        const int value = value_dist(rng);
                        tree.emplace_back(value);
                        expected.push_back(value);
                    } else if (op == 3) {
                        tree.pop_back();
                        expected.pop_back();
                    } else {
                        tree.pop_front();
                        expected.erase(expected.begin());
                    }
                    if (!check_invariants(tree, expected)) break;
                }
            }
        }
    }
}
