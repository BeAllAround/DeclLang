#include <cstddef>
#include <iostream>
#include <new>
#include <type_traits>
#include <vector>

struct Arena {
    int id;
    void* allocate(std::size_t bytes) { return ::operator new(bytes); }
    void deallocate(void* p, std::size_t) { ::operator delete(p); }
};

template <typename T>
struct ArenaAllocator {
    using value_type = T;

    // 1. Propagation traits
    using propagate_on_container_copy_assignment = std::false_type; // Keep target's arena on copy
    using propagate_on_container_move_assignment = std::true_type;  // Steal pointer + arena on move
    using propagate_on_container_swap            = std::true_type;  // Safe swap between different arenas

    Arena* arena;

    explicit ArenaAllocator(Arena* a) noexcept : arena(a) {}

    template <typename U>
    ArenaAllocator(const ArenaAllocator<U>& other) noexcept : arena(other.arena) {}

    T* allocate(std::size_t n) {
        return static_cast<T*>(arena->allocate(n * sizeof(T)));
    }

    void deallocate(T* p, std::size_t n) noexcept {
        arena->deallocate(p, n * sizeof(T));
    }

    // 2. Prevent temporary stack/local arenas from leaking into copy-constructed containers
    ArenaAllocator select_on_container_copy_construction() const {
        return ArenaAllocator(arena); // Or return a global/default fallback Arena*
    }

    bool operator==(const ArenaAllocator& rhs) const noexcept { return arena == rhs.arena; }
    bool operator!=(const ArenaAllocator& rhs) const noexcept { return arena != rhs.arena; }
};

int main() {
    Arena a1{1}, a2{2};
    std::vector<int, ArenaAllocator<int>> v1({1, 2, 3}, ArenaAllocator<int>(&a1));
    std::vector<int, ArenaAllocator<int>> v2({4, 5, 6}, ArenaAllocator<int>(&a2));

    // POCCA is false: v2 keeps a2, copies elements into a2
    v2 = v1;
    std::cout << "After copy assign, v2 arena: " << v2.get_allocator().arena->id << "\n"; // 2

    // POCMA is true: v2 adopts a1 and steals v1's buffer in O(1)
    v2 = std::move(v1);
    std::cout << "After move assign, v2 arena: " << v2.get_allocator().arena->id << "\n"; // 1
}
