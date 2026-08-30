#include <functional.hpp>
#include <cstdarg>
#include <iostream>

using namespace utils::fp;

int f(int count, ...) {
    int result = 0;
    std::va_list args;
    va_start(args, count);
    for (int i = 1; i <= count; ++i) {
        result += va_arg(args, int) * i;
    }
    va_end(args);
    return result;
}

const auto g = f
    | adaptors::drop_params<1> // f1
    | adaptors::reverse_params
;

const auto h =
       (adaptors::reverse_params ^ arity<2>, adaptors::reverse_params ^ variadic, adaptors::reverse_params ^ arity<2>)
    >> (replace(3) ^ arity<0>, f ^ arity<2>, f ^ variadic, f ^ arity<2>)
    >> (f ^ variadic)
    >> end
;

int main() {
    //    g(0, 1, 2, 3, 4, 5, 6, 7, 8)
    // = f1(8, 7, 6, 5, 4, 3, 2, 1, 0)
    // =  f(7, 6, 5, 4, 3, 2, 1, 0)
    std::cout << "Result: " << g(0, 1, 2, 3, 4, 5, 6, 7, 8)
        << ", Expected: " << f(7, 6, 5, 4, 3, 2, 1, 0) << '\n';
    // Output: "Result: 56, Expected: 56"

    //   (0, 1, 2, 3, 4, 5, 4, 7, 1)
    //    |--|  |-----------|  |--|
    //   (1, 0, 4, 5, 4, 3, 2, 1, 7)
    // |  |__|  |___________|  |__|
    // ^->| ^->|     ^->|       ^-------->|
    //   (3,   f(1, 0), f(4, 5, 4, 3, 2), f(1, 7))
    //    |-------------------------------|
    //   (f(3, f(1, 0), f(4, 5, 4, 3, 2), f(1, 7)))
    // => f(3, f(1, 0), f(4, 5, 4, 3, 2), f(1, 7))
    std::cout << "Result: " << h(0, 1, 2, 3, 4, 5, 4, 7, 1)
        << ", Expected: " << f(3, f(1, 0), f(4, 5, 4, 3, 2), f(1, 7));
    // Output: "Result: 81, Expected: 81"
}