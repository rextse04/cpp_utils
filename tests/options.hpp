#pragma once
#include <boost/program_options.hpp>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace utils::test {
    namespace po = boost::program_options;

    template <typename T>
    struct test_options_param {
        const char* name;
        const char* desc;
        std::optional<T> default_value;
    };

    inline class test_options_t {
    private:
        po::options_description desc_{"Test options"};
        po::variables_map vars_;
        std::unordered_set<std::string> names_;
        std::vector<std::string> forwarded_args_;
        std::vector<char*> forwarded_argv_;
        bool parsed_ = false;

        void require_parsed() const {
            if (!parsed_) throw std::logic_error("test options have not been parsed");
        }
    public:
        static constexpr test_options_param<unsigned> iterations{
            "iterations", "Number of randomized trials.", std::nullopt};
        static constexpr test_options_param<unsigned> seed{
            "seed", "Seed for a randomized test.", std::nullopt};

        template <typename T>
        void subscribe(const test_options_param<T>& param) {
            if (parsed_) throw std::logic_error("cannot subscribe after test options are parsed");
            if (!names_.insert(param.name).second) {
                throw std::logic_error(std::string("duplicate test option: ") + param.name);
            }
            if (param.default_value) {
                desc_.add_options()(param.name, po::value<T>()->default_value(*param.default_value), param.desc);
            } else {
                desc_.add_options()(param.name, po::value<T>(), param.desc);
            }
        }

        bool parse(int argc, char** argv) {
            if (parsed_) throw std::logic_error("test options have already been parsed");
            desc_.add_options()("help-tests", "Show test options.");
            auto parsed = po::command_line_parser(argc, argv)
                .options(desc_)
                .allow_unregistered()
                .run();
            po::store(parsed, vars_);
            po::notify(vars_);
            parsed_ = true;
            if (vars_.count("help-tests")) return false;

            forwarded_args_ = po::collect_unrecognized(parsed.options, po::include_positional);
            forwarded_argv_.clear();
            forwarded_argv_.push_back(argv[0]);
            for (std::string& arg : forwarded_args_) forwarded_argv_.push_back(arg.data());
            return true;
        }

        const po::options_description& description() const { return desc_; }

        bool contains(const char* name) const {
            require_parsed();
            return vars_.count(name) != 0;
        }

        template <typename T>
        T get(const char* name) {
            require_parsed();
            if (!vars_.count(name)) throw std::logic_error(std::string("missing test option: ") + name);
            return vars_[name].as<T>();
        }

        template <typename T>
        T get(const test_options_param<T>& param) {
            return get<T>(param.name);
        }

        int forwarded_argc() const { return static_cast<int>(forwarded_argv_.size()); }
        char** forwarded_argv() { return forwarded_argv_.data(); }
    } test_options;
}
