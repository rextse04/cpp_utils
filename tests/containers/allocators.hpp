#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <new>
#include <vector>
#include <type_traits>
#include <utility>

// Pathological allocators for container tests.
//
// Each allocator below meets [allocator.requirements.general] and
// [allocator.requirements.completeness]:
// - value_type, allocate, deallocate, and a converting constructor are provided;
// - optional members are either omitted, so allocator_traits supplies the default,
//   or defined with the semantics required by the corresponding remarks;
// - copy and move leave the source allocator unchanged and equal to the result,
//   because allocator move is specified not to modify the source;
// - operator== is true only when storage from one instance can be deallocated
//   through the other, and the relation is reflexive, symmetric, and transitive.
//
// Fancy pointers meet Cpp17NullablePointer and, for object types,
// Cpp17RandomAccessIterator, including
// addressof(*(p + n)) == addressof(*p) + n.
// pointer_traits::pointer_to is provided because [allocator.requirements.general]
// requires that expression to be well-formed.

namespace utils::test {
    struct allocation_registry;
    std::map<void*, allocation_registry*>& allocation_owners();

    struct allocation_registry {
        struct record {
            std::size_t bytes;
            std::size_t count;
            std::size_t alignment;
        };

        std::size_t allocations = 0;
        std::size_t deallocations = 0;
        std::size_t constructs = 0;
        std::size_t destroys = 0;
        std::size_t mismatches = 0;
        std::size_t allocation_limit = std::numeric_limits<std::size_t>::max();
        std::size_t max_allocation = std::numeric_limits<std::size_t>::max();
        bool poison = false;
        std::map<void*, record> live;

        void* allocate_bytes(std::size_t bytes, std::size_t alignment, std::size_t count) {
            if (count > max_allocation || allocations >= allocation_limit) throw std::bad_alloc();
            void* memory = ::operator new(bytes, std::align_val_t(alignment));
            live.emplace(memory, record{bytes, count, alignment});
            allocation_owners()[memory] = this;
            ++allocations;
            return memory;
        }

        void deallocate_bytes(void* memory, std::size_t count) noexcept {
            const auto owner = allocation_owners().find(memory);
            if (owner == allocation_owners().end() || owner->second != this) {
                ++mismatches;
                if (owner != allocation_owners().end()) owner->second->deallocate_bytes(memory, count);
                return;
            }
            const auto it = live.find(memory);
            if (it == live.end() || it->second.count != count) {
                ++mismatches;
                return;
            }
            if (poison) {
                auto* bytes = static_cast<unsigned char*>(memory);
                for (std::size_t i = 0; i < it->second.bytes; ++i) bytes[i] = 0xDD;
            }
            ::operator delete(memory, std::align_val_t(it->second.alignment));
            live.erase(it);
            allocation_owners().erase(memory);
            ++deallocations;
        }

        bool clean() const noexcept {
            return live.empty() && mismatches == 0 && allocations == deallocations;
        }
    };

    inline std::map<void*, allocation_registry*>& allocation_owners() {
        static std::map<void*, allocation_registry*> owners;
        return owners;
    }

    template <typename Options>
    allocation_registry& shared_registry() {
        static allocation_registry registry;
        return registry;
    }

    inline allocation_registry& retained_registry() {
        static std::vector<std::unique_ptr<allocation_registry>> registries;
        registries.push_back(std::make_unique<allocation_registry>());
        return *registries.back();
    }

    struct allocator_options {
        static constexpr bool propagate_on_container_copy_assignment = false;
        static constexpr bool propagate_on_container_move_assignment = false;
        static constexpr bool propagate_on_container_swap = false;
        static constexpr bool is_always_equal = false;
        static constexpr bool copy_construction_keeps_allocator = true;
        static constexpr bool fancy_pointer = false;
        static constexpr bool poison_freed_storage = false;
    };

    struct propagating_options : allocator_options {
        static constexpr bool propagate_on_container_copy_assignment = true;
        static constexpr bool propagate_on_container_move_assignment = true;
        static constexpr bool propagate_on_container_swap = true;
    };

    struct always_equal_options : allocator_options {
        static constexpr bool is_always_equal = true;
    };

    struct fresh_copy_options : allocator_options {
        static constexpr bool copy_construction_keeps_allocator = false;
    };

    struct fancy_options : allocator_options {
        static constexpr bool fancy_pointer = true;
    };

    struct poison_options : allocator_options {
        static constexpr bool poison_freed_storage = true;
    };

    template <typename T>
    class fancy_pointer {
    public:
        using element_type = T;
        using difference_type = std::ptrdiff_t;
        using iterator_category = std::random_access_iterator_tag;
        using iterator_concept = std::random_access_iterator_tag;
        using value_type = std::remove_cv_t<T>;
        using reference = T&;
        template <typename U>
        using rebind = fancy_pointer<U>;

        struct hidden_address {};

        constexpr fancy_pointer() noexcept = default;
        constexpr fancy_pointer(std::nullptr_t) noexcept : ptr_(nullptr) {}
        explicit constexpr fancy_pointer(T* ptr) noexcept : ptr_(ptr) {}

        template <typename U>
        requires std::convertible_to<U*, T*>
        constexpr fancy_pointer(const fancy_pointer<U>& other) noexcept : ptr_(other.get()) {}

        static constexpr fancy_pointer pointer_to(T& value) noexcept {
            return fancy_pointer(std::addressof(value));
        }

        constexpr T* get() const noexcept { return ptr_; }
        constexpr T& operator*() const noexcept { return *ptr_; }
        constexpr T* operator->() const noexcept { return ptr_; }
        constexpr explicit operator bool() const noexcept { return ptr_ != nullptr; }

        // A container that writes &pointer instead of std::addressof sees this type,
        // not fancy_pointer*.
        constexpr hidden_address operator&() const noexcept { return {}; }

        constexpr fancy_pointer& operator++() noexcept {
            ++ptr_;
            return *this;
        }
        constexpr fancy_pointer operator++(int) noexcept {
            fancy_pointer copy = *this;
            ++*this;
            return copy;
        }
        constexpr fancy_pointer& operator--() noexcept {
            --ptr_;
            return *this;
        }
        constexpr fancy_pointer operator--(int) noexcept {
            fancy_pointer copy = *this;
            --*this;
            return copy;
        }
        constexpr fancy_pointer& operator+=(difference_type n) noexcept {
            ptr_ += n;
            return *this;
        }
        constexpr fancy_pointer& operator-=(difference_type n) noexcept {
            ptr_ -= n;
            return *this;
        }
        constexpr fancy_pointer operator+(difference_type n) const noexcept {
            return fancy_pointer(ptr_ + n);
        }
        constexpr fancy_pointer operator-(difference_type n) const noexcept {
            return fancy_pointer(ptr_ - n);
        }
        constexpr difference_type operator-(fancy_pointer other) const noexcept { return ptr_ - other.ptr_; }
        constexpr T& operator[](difference_type n) const noexcept { return ptr_[n]; }

        friend constexpr fancy_pointer operator+(difference_type n, fancy_pointer ptr) noexcept { return ptr + n; }
        friend constexpr bool operator==(fancy_pointer lhs, fancy_pointer rhs) noexcept { return lhs.ptr_ == rhs.ptr_; }
        friend constexpr bool operator==(fancy_pointer lhs, std::nullptr_t) noexcept { return lhs.ptr_ == nullptr; }
        friend constexpr std::strong_ordering operator<=>(fancy_pointer lhs, fancy_pointer rhs) noexcept {
            return lhs.ptr_ <=> rhs.ptr_;
        }

    private:
        T* ptr_ = nullptr;

        template <typename>
        friend class fancy_pointer;
    };

    template <>
    class fancy_pointer<void> {
    public:
        using element_type = void;
        using difference_type = std::ptrdiff_t;
        template <typename U>
        using rebind = fancy_pointer<U>;

        constexpr fancy_pointer() noexcept = default;
        constexpr fancy_pointer(std::nullptr_t) noexcept : ptr_(nullptr) {}
        explicit constexpr fancy_pointer(void* ptr) noexcept : ptr_(ptr) {}

        template <typename U>
        requires (!std::is_void_v<U>)
        constexpr fancy_pointer(const fancy_pointer<U>& other) noexcept : ptr_(other.get()) {}

        constexpr void* get() const noexcept { return ptr_; }
        constexpr explicit operator bool() const noexcept { return ptr_ != nullptr; }

        friend constexpr bool operator==(fancy_pointer lhs, fancy_pointer rhs) noexcept { return lhs.ptr_ == rhs.ptr_; }
        friend constexpr bool operator==(fancy_pointer lhs, std::nullptr_t) noexcept { return lhs.ptr_ == nullptr; }

    private:
        void* ptr_ = nullptr;
    };

    template <>
    class fancy_pointer<const void> {
    public:
        using element_type = const void;
        using difference_type = std::ptrdiff_t;
        template <typename U>
        using rebind = fancy_pointer<U>;

        constexpr fancy_pointer() noexcept = default;
        constexpr fancy_pointer(std::nullptr_t) noexcept : ptr_(nullptr) {}
        explicit constexpr fancy_pointer(const void* ptr) noexcept : ptr_(ptr) {}

        template <typename U>
        constexpr fancy_pointer(const fancy_pointer<U>& other) noexcept : ptr_(other.get()) {}

        constexpr const void* get() const noexcept { return ptr_; }
        constexpr explicit operator bool() const noexcept { return ptr_ != nullptr; }

        friend constexpr bool operator==(fancy_pointer lhs, fancy_pointer rhs) noexcept { return lhs.ptr_ == rhs.ptr_; }
        friend constexpr bool operator==(fancy_pointer lhs, std::nullptr_t) noexcept { return lhs.ptr_ == nullptr; }

    private:
        const void* ptr_ = nullptr;
    };
}

template <typename T>
struct std::pointer_traits<utils::test::fancy_pointer<T>> {
    using pointer = utils::test::fancy_pointer<T>;
    using element_type = T;
    using difference_type = std::ptrdiff_t;
    template <typename U>
    using rebind = utils::test::fancy_pointer<U>;

    static constexpr pointer pointer_to(std::conditional_t<std::is_void_v<T>, char, T>& value) noexcept
    requires (!std::is_void_v<T>) {
        return pointer::pointer_to(value);
    }

    static constexpr T* to_address(pointer ptr) noexcept { return ptr.get(); }
};

namespace utils::test {
    template <typename T, typename Options = allocator_options>
    class pathological_allocator {
    public:
        using value_type = T;
        using size_type = std::size_t;
        using difference_type = std::ptrdiff_t;
        using propagate_on_container_copy_assignment =
            std::bool_constant<Options::propagate_on_container_copy_assignment>;
        using propagate_on_container_move_assignment =
            std::bool_constant<Options::propagate_on_container_move_assignment>;
        using propagate_on_container_swap = std::bool_constant<Options::propagate_on_container_swap>;
        using is_always_equal = std::bool_constant<Options::is_always_equal>;
        static constexpr bool keeps_allocator_on_copy_construction =
            Options::copy_construction_keeps_allocator || Options::is_always_equal;

        using pointer = std::conditional_t<Options::fancy_pointer, fancy_pointer<T>, T*>;
        using const_pointer = std::conditional_t<Options::fancy_pointer, fancy_pointer<const T>, const T*>;
        using void_pointer = std::conditional_t<Options::fancy_pointer, fancy_pointer<void>, void*>;
        using const_void_pointer = std::conditional_t<Options::fancy_pointer, fancy_pointer<const void>, const void*>;

        template <typename U>
        struct rebind {
            using other = pathological_allocator<U, Options>;
        };

        pathological_allocator() noexcept : registry_(default_registry_for_options()) {
            registry_->poison = Options::poison_freed_storage;
        }
        explicit pathological_allocator(allocation_registry& registry) noexcept : registry_(&registry) {
            registry_->poison = Options::poison_freed_storage;
        }
        pathological_allocator(const pathological_allocator& other) noexcept = default;
        pathological_allocator(pathological_allocator&& other) noexcept : registry_(other.registry_) {}

        template <typename U>
        pathological_allocator(const pathological_allocator<U, Options>& other) noexcept : registry_(other.registry()) {}

        pathological_allocator& operator=(const pathological_allocator&) noexcept = default;
        pathological_allocator& operator=(pathological_allocator&& other) noexcept {
            registry_ = other.registry_;
            return *this;
        }

        pointer allocate(size_type n) { return allocate(n, const_void_pointer{}); }
        pointer allocate(size_type n, const_void_pointer) {
            if (n == 0) return pointer{};
            if (n > std::numeric_limits<size_type>::max() / sizeof(T)) throw std::bad_array_new_length();
            void* memory = registry_->allocate_bytes(n * sizeof(T), alignof(T), n);
            return pointer_from(static_cast<T*>(memory));
        }
        void deallocate(pointer ptr, size_type n) noexcept {
            if (!ptr) return;
            registry_->deallocate_bytes(raw_pointer(ptr), n);
        }

        size_type max_size() const noexcept { return registry_->max_allocation; }

        template <typename U, typename... Args>
        void construct(U* ptr, Args&&... args) {
            std::construct_at(ptr, std::forward<Args>(args)...);
            ++registry_->constructs;
        }
        template <typename U>
        void destroy(U* ptr) {
            std::destroy_at(ptr);
            ++registry_->destroys;
        }

        pathological_allocator select_on_container_copy_construction() const {
            if constexpr (Options::copy_construction_keeps_allocator || Options::is_always_equal) {
                return *this;
            } else {
                allocation_registry& fresh = retained_registry();
                fresh.poison = Options::poison_freed_storage;
                fresh.allocation_limit = registry_->allocation_limit;
                fresh.max_allocation = registry_->max_allocation;
                return pathological_allocator(fresh);
            }
        }

        allocation_registry* registry() const noexcept { return registry_; }

        template <typename U>
        friend bool operator==(const pathological_allocator& lhs, const pathological_allocator<U, Options>& rhs) noexcept {
            return Options::is_always_equal || lhs.registry_ == rhs.registry();
        }

    private:
        allocation_registry* registry_;

        static allocation_registry* default_registry_for_options() noexcept {
            return &shared_registry<Options>();
        }
        static pointer pointer_from(T* ptr) noexcept {
            if constexpr (Options::fancy_pointer) return pointer(ptr);
            else return ptr;
        }
        static T* raw_pointer(pointer ptr) noexcept {
            if constexpr (Options::fancy_pointer) return ptr.get();
            else return ptr;
        }

        template <typename, typename>
        friend class pathological_allocator;
    };

    template <typename T>
    using tracking_allocator = pathological_allocator<T, allocator_options>;

    template <typename T>
    using propagating_allocator = pathological_allocator<T, propagating_options>;

    template <typename T>
    using always_equal_allocator = pathological_allocator<T, always_equal_options>;

    template <typename T>
    using fresh_copy_allocator = pathological_allocator<T, fresh_copy_options>;

    template <typename T>
    using fancy_allocator = pathological_allocator<T, fancy_options>;

    template <typename T>
    using poison_allocator = pathological_allocator<T, poison_options>;

    inline allocation_registry& fresh_registry() {
        return retained_registry();
    }
}
