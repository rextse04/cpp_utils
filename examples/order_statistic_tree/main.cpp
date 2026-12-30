#include <containers/order_statistic_tree.hpp>
#include <cstddef>
#include <vector>
#include <list>
#include <chrono>
#include <string_view>
#include <print>
#include <iostream>
#include <ranges.hpp>

using namespace utils;

order_statistic_tree<std::size_t> josephus_ost(std::size_t n, std::size_t k) {
    order_statistic_tree<std::size_t> people(std::from_range, views::indices(n)), eliminated;
    std::size_t rank = 0;
    while (people.size() > 1) {
        rank = (rank + k - 1) % people.size();
        eliminated.push_back(people[rank]);
        people.erase(rank);
    }
    return eliminated;
}
std::vector<std::size_t> josephus_vector(std::size_t n, std::size_t k) {
    std::vector<std::size_t> people(std::from_range, views::indices(n)), eliminated;
    eliminated.reserve(n);
    std::size_t rank = 0;
    while (people.size() > 1) {
        rank = (rank + k - 1) % people.size();
        eliminated.push_back(people[rank]);
        people.erase(people.begin() + rank);
    }
    return eliminated;
}
std::list<std::size_t> josephus_list(std::size_t n, std::size_t k) {
    std::list<std::size_t> people(std::from_range, views::indices(n)), eliminated;
    auto it = people.begin();
    while (people.size() > 1) {
        for (std::size_t s = 1; s < k; ++s) {
            if (++it == people.end()) it = people.begin();
        }
        eliminated.push_back(*it);
        it = people.erase(it);
        if (it == people.end()) it = people.begin();
    }
    return eliminated;
}
void time_run(std::string_view name, auto&& f, std::size_t n, std::size_t k, std::size_t limit = 32) {
    const auto start = std::chrono::high_resolution_clock::now();
    const auto result = f(n, k);
    const auto stop = std::chrono::high_resolution_clock::now();
    const auto duration = stop - start;
    std::println("{} (n={}, k={}): {}", name, n, k, duration);
    if (limit) std::println("First {} eliminated: {}", limit, result | views::take(limit));
}

int main() {
    std::size_t n, k, t;
    std::print("n: ");
    std::cin >> n;
    std::print("k: ");
    std::cin >> k;
    std::print("trials: ");
    std::cin >> t;

    for (std::size_t i = 0; i < t; ++i) {
        std::println("Trial {}:", i+1);
        time_run("ost", josephus_ost, n, k);
        time_run("vector", josephus_vector, n, k);
        time_run("list", josephus_list, n, k);
        std::println();
    }
}