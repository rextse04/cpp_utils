#define BOOST_TEST_MODULE functional.hpp
#include <common.hpp>
#include <functional.hpp>
#include <meta.hpp>
#include <lifetime_tracker.hpp>
#include <string>
#include <string_view>
#include <functional>
#include <sstream>
#include <cstddef>

using namespace utils;
using namespace utils::fp;
using namespace utils::test;
using namespace std::string_literals;
using namespace std::string_view_literals;

struct traits_test_1 {
    static void f(int) noexcept;
    void g(int, int) const noexcept;
    int h(int) volatile;
};
BOOST_AUTO_TEST_CASE(traits_test) {
#define F(T, U) BOOST_CHECK_EQUAL_TYPES(function_decay_t<T>, U)
    F(void(int), void(int));
    F(void(*)(int), void(int));
    F(void(*)(int) noexcept, void(int));
    F(void(&)(int), void(int));
    F(void(&)(int) noexcept, void(int));
    F(void(&&)(int) noexcept, void(int));
    F(decltype(&traits_test_1::f), void(int));
    F(decltype(&traits_test_1::g), void(int, int));
    F(decltype(&traits_test_1::h), int(int));
    F(decltype([]{ return 0; }), int());
    F(decltype([] noexcept { return 0; }), int());
    F(decltype([] static { return 0; }), int());
    int x = 0;
    F(decltype([&x]{ return x; }), int());
    F(decltype([&x] noexcept { return x; }), int());
    F(decltype([&x] mutable { return x; }), int());
#undef F
}

template <typename T>
std::string ref_string() {
    std::string out;
    if (std::is_const_v<std::remove_reference_t<T>>) out += "const";
    if (std::is_lvalue_reference_v<T>) out += '&';
    if (std::is_rvalue_reference_v<T>) out += "&&";
    return out;
}
struct tuple_test_1 {
    template <typename Self>
    std::string operator()(this Self&&, int) { return ref_string<Self&&>(); }
};
struct tuple_test_2 {
    template <typename T>
    static std::string operator()(T&&) { return ref_string<T&&>(); }
};
using tuple_test_types = meta::cartesian_product_t<
    std::tuple<tuple_test_1&, const tuple_test_1&, tuple_test_1&&, const tuple_test_1&&>,
    std::tuple<tuple_test_2&, const tuple_test_2&, tuple_test_2&&, const tuple_test_2&&>,
    std::tuple<int&, const int&, int&&, const int&&>>;
BOOST_AUTO_TEST_CASE_TEMPLATE(tuple_test, T, tuple_test_types) {
    using TT1 = std::tuple_element_t<0, T>;
    using TT2 = std::tuple_element_t<1, T>;
    using C = std::tuple_element_t<2, T>;
    tuple_test_1 tt1; tuple_test_2 tt2; int c = 0;
    const auto r = forward_as_tuple(static_cast<TT1>(tt1), static_cast<TT2>(tt2))(static_cast<C>(c));
    BOOST_CHECK_EQUAL(std::get<0>(r), ref_string<TT1>());
    BOOST_CHECK_EQUAL(std::get<1>(r), ref_string<C>());
}

const std::string p = "A really long string to disable small-string optimization.";
struct string_builder {
    std::string prefix;
    template <typename... Args>
    std::string operator()(Args&&... args) const {
        std::stringstream ss;
        ss << prefix;
        ((ss << ' ' << std::forward<Args>(args)), ...);
        return ss.str();
    }
};
struct string_info {
    std::size_t size;
    char front, back;
    explicit string_info(const std::string& s) : size(s.size()), front(s.front()), back(s.back()) {}
};
BOOST_AUTO_TEST_CASE(pipeline_test) {
    std::string p2 = p;
    const auto f1 = string_builder(p2)
        | adaptors::common_cast_params<meta::always<std::type_identity<std::string>>::trait>
        | adaptors::take_params<6>
        | adaptors::drop_params<3>
        | adaptors::rotate_params<-8>
        | adaptors::map_params<1, 2, 3, 4, 5, 0>
        | adaptors::reverse_params
    ;
    const auto f2 = string_builder(p2) | adaptors::drop_params<1>;
    const auto f3 = string_builder(p2) | adaptors::asg_wrap<> | adaptors::take_params<2>;
    const auto f4 = string_builder(p2)
        | adaptors::cast_result<meta::always<std::type_identity<string_info>>::trait>;
    p2 = "If this appears in the output, there is something wrong with lifetime management.";
    BOOST_CHECK_EQUAL(f1(std::initializer_list{0}, 1.0, 2, "3", "4"s, std::initializer_list{'5'}), p + " 5 4 3");
    BOOST_CHECK_EQUAL(f2(), p);
    BOOST_CHECK_EQUAL(f2(1, 2, 3), p + " 2 3");
    std::string s = "0";
    BOOST_CHECK_EQUAL(f3(s, "1", 2, 3, 4, 5), p + " 0 1");
    BOOST_CHECK_EQUAL(s, p + " 0 1");
    string_info r4 = f4("0");
    BOOST_CHECK_EQUAL(r4.size, (p + " 0").size());
    BOOST_CHECK_EQUAL(r4.front, 'A');
    BOOST_CHECK_EQUAL(r4.back, '0');
}

BOOST_AUTO_TEST_CASE(pipeline_lifetime_test) {
    const auto f = decaying_identity{}
        | adaptors::take_params<1>
        | adaptors::drop_params<2>
        | adaptors::map_params<0, 2, 1, 3, 4, 5>
        | adaptors::reverse_params
    ;
    lifetime_tracker lt;
    lifetime_tracker::clear();
    const auto r1 = f(0, 1, 2, 3, lifetime_tracker{}, lt);
    BOOST_CHECK_EQUAL(lifetime_tracker::default_construction.size(), 1);
    BOOST_CHECK_EQUAL(lifetime_tracker::copy_construction.size(), 0);
    BOOST_CHECK_EQUAL(lifetime_tracker::move_construction.size(), 1);
    BOOST_CHECK_EQUAL(lifetime_tracker::copy_assignment.size(), 0);
    BOOST_CHECK_EQUAL(lifetime_tracker::move_assignment.size(), 0);
    BOOST_CHECK_EQUAL(lifetime_tracker::destruction.size(), 1);
    lifetime_tracker::clear();
    const auto r2 = f(0, 1, std::move(lt), lt, lt, lifetime_tracker{});
    BOOST_CHECK_EQUAL(lifetime_tracker::default_construction.size(), 1);
    BOOST_CHECK_EQUAL(lifetime_tracker::copy_construction.size(), 1);
    BOOST_CHECK_EQUAL(lifetime_tracker::move_construction.size(), 0);
    BOOST_CHECK_EQUAL(lifetime_tracker::copy_assignment.size(), 0);
    BOOST_CHECK_EQUAL(lifetime_tracker::move_assignment.size(), 0);
    BOOST_CHECK_EQUAL(lifetime_tracker::destruction.size(), 1);
}

BOOST_AUTO_TEST_CASE(composition_test) {
    const auto f1 = (adaptors::reverse_params ^ arity<2>, adaptors::reverse_params ^ variadic, adaptors::reverse_params ^ arity<1>)
        >> (identity{} ^ variadic, adaptors::drop_params<1> ^ arity<1>)
        >> (string_builder("a") ^ arity<1>, string_builder("b") ^ arity<2>, string_builder("c") ^ variadic)
        >> (adaptors::map_params<1, 0, 2> ^ variadic)
        >> (adaptors::rotate_params<10> ^ variadic)
        >> (adaptors::repeat_params<2> ^ variadic)
        >> (string_builder("d") ^ variadic)
        >> end;
    BOOST_CHECK_EQUAL(f1('0', "1"s, "2"sv, 3, 4.0, std::byte(5)), "d c 3 2 c 3 2 b 0 4 b 0 4 a 1 a 1");
    const auto f2 =
        +(string_builder("a") ^ arity<2>, string_builder("b") ^ arity<1>, string_builder("c") ^ variadic);
    const auto r2 = make_tuple_from(f2(0, 1, 2, 3, 4, 5));
    BOOST_CHECK_EQUAL(get<0>(r2), "a 0 1");
    BOOST_CHECK_EQUAL(get<1>(r2), "b 2");
    BOOST_CHECK_EQUAL(get<2>(r2), "c 3 4 5");
}

BOOST_AUTO_TEST_CASE(composition_lifetime_test) {
    const auto f = (adaptors::reverse_params ^ arity<2>, adaptors::reverse_params ^ variadic, adaptors::reverse_params ^ arity<1>)
        >> (identity{} ^ variadic, adaptors::drop_params<1> ^ arity<1>)
        >> (adaptors::map_params<0, 2, 4> ^ variadic)
        >> end;
    lifetime_tracker lt;
    lifetime_tracker::clear();
    const auto r1 = f(0, lifetime_tracker{}, 2, 3, lt, lt);
    BOOST_CHECK_EQUAL(lifetime_tracker::default_construction.size(), 1);
    BOOST_CHECK_EQUAL(lifetime_tracker::copy_construction.size(), 0);
    BOOST_CHECK_EQUAL(lifetime_tracker::move_construction.size(), 1);
    BOOST_CHECK_EQUAL(lifetime_tracker::copy_assignment.size(), 0);
    BOOST_CHECK_EQUAL(lifetime_tracker::move_assignment.size(), 0);
    BOOST_CHECK_EQUAL(lifetime_tracker::destruction.size(), 1);
    lifetime_tracker::clear();
    const auto r2 = f(0, lt, std::move(lt), lt, lt, lifetime_tracker{});
    BOOST_CHECK_EQUAL(lifetime_tracker::default_construction.size(), 1);
    BOOST_CHECK_EQUAL(lifetime_tracker::copy_construction.size(), 1);
    BOOST_CHECK_EQUAL(lifetime_tracker::move_construction.size(), 0);
    BOOST_CHECK_EQUAL(lifetime_tracker::copy_assignment.size(), 0);
    BOOST_CHECK_EQUAL(lifetime_tracker::move_assignment.size(), 0);
    BOOST_CHECK_EQUAL(lifetime_tracker::destruction.size(), 1);
}