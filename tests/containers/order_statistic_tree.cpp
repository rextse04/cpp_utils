#define BOOST_TEST_MODULE containers/order_statistic_tree.hpp
#include <common.hpp>
#include <containers/order_statistic_tree.hpp>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <array>
#include <string_view>

using namespace utils;

using OST = order_statistic_tree<std::string>;
using OSTT = detail::test::order_statistic_tree;

namespace utils::detail::test {
    struct order_statistic_tree {
        struct node_info {
            std::size_t rank, left_size, right_size, size, left_height, right_height, height;
        };
        using report_type = std::unordered_map<OST::node::pointer, node_info>;
        static void do_build_report(const OST& t, report_type& report, OST::node::pointer nd) {
            if (!nd) return;
            do_build_report(t, report, nd->left);
            do_build_report(t, report, nd->right);
            node_info info;
            info.rank = 0;
            info.left_size = report[nd->left].size;
            info.right_size = report[nd->right].size;
            info.size = info.left_size + info.right_size + 1;
            info.left_height = report[nd->left].height;
            info.right_height = report[nd->right].height;
            info.height = std::max(info.left_height, info.right_height) + 1;
            report.insert({nd, info});
        }
        static report_type build_report(const OST& t) {
            report_type report;
            do_build_report(t, report, t.root_);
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
        static void check_invariants(const OST& t) {
            const report_type report = build_report(t);
            BOOST_CHECK(report.contains(t.end_));
            for (const auto& [nd, info] : report) {
                if (!nd) continue;
                BOOST_TEST_CONTEXT("rank = " << info.rank) {
                    BOOST_CHECK_EQUAL(nd->left_size, info.left_size);
                    const std::ptrdiff_t balance = info.right_height - info.left_height;
                    BOOST_CHECK_EQUAL(nd->balance, balance);
                    BOOST_CHECK_GE(balance, -1); BOOST_CHECK_LE(balance, 1);
                    if (nd->left) BOOST_CHECK_EQUAL(nd->left->parent, nd);
                    if (nd->right) BOOST_CHECK_EQUAL(nd->right->parent, nd);
                }
            }
        }
    };
}

#define VALUES_INIT "zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"
static constexpr std::array<std::string_view, 10> values{VALUES_INIT};

static void basic_test_empty_check(const OST& t, bool empty = true) {
    BOOST_CHECK_EQUAL(t.empty(), empty);
    BOOST_CHECK_EQUAL(t.size() == 0, empty);
    BOOST_CHECK_EQUAL(t.begin() == t.end(), empty);
    if (empty) BOOST_CHECK_THROW(t.at(0), std::out_of_range);
    BOOST_CHECK_EQUAL(t.lookup(0).has_value(), !empty);
}
static void basic_test_element_check(const OST& t, std::size_t i, std::string_view value) {
    BOOST_CHECK_EQUAL(t[i], value);
    BOOST_CHECK_EQUAL(t.at(i), value);
    BOOST_CHECK_EQUAL(*t.lookup(i), value);
    BOOST_CHECK_EQUAL(*t.find(i), value);
    BOOST_CHECK_EQUAL(*t.lower_bound(i), value);
}
static void basic_test_core(const OST& t) {
    BOOST_CALL_TEST_PROC(basic_test_empty_check, t, false);
    BOOST_CHECK_EQUAL(t.size(), values.size());
    for (std::size_t i = 0; i < values.size(); ++i) {
        BOOST_CALL_TEST_PROC(basic_test_element_check, t, i, values[i]);
        if (i+1 != values.size()) BOOST_CHECK_EQUAL(*t.upper_bound(i), values[i+1]);
        BOOST_CHECK_EQUAL_COLLECTIONS(t.equal_range(i).first, t.equal_range(i).second, values.begin() + i, values.begin() + i + 1);
    }
    BOOST_CHECK_EQUAL_COLLECTIONS(t.begin(), t.end(), values.begin(), values.end());
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
}
static void basic_test_clear(OST& t) {
    t.clear();
    BOOST_CALL_TEST_PROC(basic_test_empty_check, t);
}
BOOST_AUTO_TEST_CASE(basic_test) {
    {
        const OST t(values.begin(), values.end());
        BOOST_CALL_TEST_PROC(basic_test_core, t);
    }
    {
        const OST t{VALUES_INIT};
        BOOST_CALL_TEST_PROC(basic_test_core, t);
    }
    {
        const OST t(std::from_range, values);
        BOOST_CALL_TEST_PROC(basic_test_core, t);
    }
    OST t;
    BOOST_CALL_TEST_PROC(basic_test_empty_check, t)

    t.assign(values.begin(), values.end());
    BOOST_CALL_TEST_PROC(basic_test_core, t);

    t.assign_range(values);
    BOOST_CALL_TEST_PROC(basic_test_core, t);
    BOOST_CALL_TEST_PROC(basic_test_clear, t);

    for (std::string_view value : values) t.emplace_back(value);
    BOOST_CALL_TEST_PROC(basic_test_core, t);
    t.push_back("ten");
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 10, "ten");
    t.push_back("eleven");
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 10, "ten");
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 11, "eleven");
    t.pop_back();
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 10, "ten");
    t.pop_back();
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(basic_test_core, t);
    t.push_front("negative one");
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 0, "negative one");
    t.emplace_front("negative two");
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 0, "negative two");
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 1, "negative one");
    t.pop_front();
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 0, "negative one");
    t.pop_front();
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(basic_test_core, t);
    BOOST_CALL_TEST_PROC(basic_test_clear, t);

    const OST u{"zero", "one", "six", "seven", "eight", "nine"};
    t = u;
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, u);
    t.insert(2, values.begin() + 2, values.begin() + 6);
    BOOST_CALL_TEST_PROC(basic_test_core, t);
    {
        OST u2 = u;
        t = std::move(u2);
    }
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    t.insert(2, "four");
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 2, "four");
    t.insert(3, "five");
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 3, "five");
    t.insert(t.find(2), "three");
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 2, "three");
    t.insert(t.find(2), "two");
    BOOST_CALL_TEST_PROC(OSTT::check_invariants, t);
    BOOST_CALL_TEST_PROC(basic_test_element_check, t, 2, "two");
    BOOST_CALL_TEST_PROC(basic_test_core, t);
    BOOST_CALL_TEST_PROC(basic_test_clear, t);
}