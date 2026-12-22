#include <cassert>


#include <iostream>
#include <limits>
#include <initializer_list>
#include <string>
#include <vector>
#include <memory>

#include <sstream>


#include <skarupke/flat_hash_map/flat_hash_map.hpp>


// g++ custom_allocator.cpp -o out.out --std=c++11 -O0 -I ~/Project

template<class T>
struct Mallocator
{
    typedef T value_type;

    Mallocator() = default;

    template<class U>
    constexpr Mallocator(const Mallocator <U>&) noexcept {}

    /*[[nodiscard]]*/ T* allocate(std::size_t n)
    {
        if (n > std::numeric_limits<std::size_t>::max() / sizeof(T))
            throw std::bad_array_new_length();

        // std::cout << "allocate(): " << n << std::endl;
        if ( T* p = static_cast<T*>(::operator new(n * sizeof(T))) ) // p != nullptr
        {
            return p;
        }

        throw std::bad_alloc();
    }

    void deallocate(T* p, std::size_t n) noexcept
    {
        // std::cout << "deallocate(): " << n << std::endl;
        ::operator delete(p);
    }

};

template<class T, class U>
bool operator==(const Mallocator <T>&, const Mallocator <U>&) { return true; }

template<class T, class U>
bool operator!=(const Mallocator <T>&, const Mallocator <U>&) { return false; }


// Comparing the two via valgrind to make sure no additional bytes are allocated or lost.
int main() {

  /*
  {

    std::vector<int> v; // Mallocator<int>> v;

    v.reserve(1000);

  }
  */


  /*
  {
    // std::string s;
    std::basic_string<char, std::char_traits<char>, Mallocator<char>> s;

    s.reserve(1000);

  }
  */

  /*
  {
    // using my_set_type = ska::flat_hash_set<int>;
    using my_set_type = ska::flat_hash_set<int, std::hash<int>, std::equal_to<int>, Mallocator<int>>;
    my_set_type set;

    set.reserve(1000);

  }
  */

  {
    // using my_map_type = ska::flat_hash_map<int, size_t>;
    
    using my_map_type = ska::flat_hash_map<
          int,
          size_t,
          std::hash<int>,
          std::equal_to<int>,
          // std::allocator< std::pair<int, size_t> >
          Mallocator< std::pair<int, size_t> >
    >;

    my_map_type map;

    map.reserve(1000);

    for(int i = 0; i < 10000; i++) {
      map[i] = i;
    }

    std::cout << map.size() << std::endl;

  }

  
  return 0;
}
