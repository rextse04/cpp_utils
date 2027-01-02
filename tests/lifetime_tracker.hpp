#pragma once
#include <vector>
#include <boost/stacktrace.hpp>

namespace utils::test {
    class lifetime_tracker {
    public:
        inline static std::vector<boost::stacktrace::stacktrace>
            default_construction, copy_construction, move_construction, copy_assignment, move_assignment, destruction;
        static void log(std::vector<boost::stacktrace::stacktrace>& log) { log.emplace_back(); }
        static void clear() {
            default_construction.clear();
            copy_construction.clear();
            move_construction.clear();
            copy_assignment.clear();
            move_assignment.clear();
            destruction.clear();
        }

        lifetime_tracker() { log(default_construction); }
        lifetime_tracker(const lifetime_tracker&) { log(copy_construction); }
        lifetime_tracker(lifetime_tracker&&) { log(move_construction); }
        lifetime_tracker& operator=(const lifetime_tracker&) { log(copy_assignment); return *this; }
        lifetime_tracker& operator=(lifetime_tracker&&) { log(move_assignment); return *this; }
        ~lifetime_tracker() { log(destruction); }
    };
}