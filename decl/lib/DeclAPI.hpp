// ORDER of Inclusion of Header Directives
// 1. C (prefix-ed) headers
// 2. STD C++
// 3. Third Party
// 4. Local

#ifndef HEADER_DECL_API // OR #pragma once

#define HEADER_DECL_API

#include <cassert>


#include <iostream>
#include <limits>
#include <initializer_list>
#include <string>
#include <vector>
#include <memory>

#include <sstream>


#include <skarupke/flat_hash_map/flat_hash_map.hpp>
#include <unordered_map>
#include <unordered_set>

#include <stack>

#include <chrono>

// #include <decl/lib/AstParserNamespace.hpp>

// USED STRICTLY WHEN NOT IN THE TESTS/API/MAIN.CPP AS THE COMPILER DOES NOT KNOW HOW TO USE THE UNION CLASS AND WILL GENERATE WARNINGS FOR POTENTIAL UNINTIALIZED VALUES/MEMBERS
// NOTE THAT THIS IS A SKARUPKE PROBLEM. See the "using hash_map = ..." below
#ifdef DECL_API_IGNORE_UNINIT
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#pragma GCC diagnostic ignored "-Wuninitialized"
#endif


#define DECL_ARGS_GET(arr, inx) (*(((arr).begin()) + inx) )


#define _BRANCH_UNREACHABLE()  __builtin_unreachable()


/*
#define COMPILE_ERROR(msg) _Pragma(#msg)
#define TRIGGER_COLLECT_ERROR() _Pragma("GCC error \"Garbage Cycle Collector doesn't work and is not properly implemented.\"")
*/



// #define DECL_CYCLE_COLLECT

/*
#ifdef DECL_CYCLE_COLLECT
TRIGGER_COLLECT_ERROR()
#endif
*/

namespace AstParser {

  class ASTNode;

}

namespace ByteCodeGenerator {
    // ByteCodeSection declaration of the ByteCodeGenerator namespace for the "Value::func_section"
    struct ByteCodeSection;
}


namespace DeclAPI
{
    class Value;
    class ObjBase;
}


namespace DeclAPI {

// There is the blocks_map for heap-allocated Decl (Obj*) objects
// and there is the blocks_map for external std::vector, flat_hash_map, std::string, etc.

using obj_pointer_type = std::uintptr_t;

#define block_cast reinterpret_cast<obj_pointer_type>

// Stateful Allocator
template<class T>
struct DeclAlloc
{

    typedef T value_type;

    /*
    // Defaults are:
    // However, due to the reference counting mechanism, the Decl objects are never moved, or copied by design - thus, there are not needed and we can rely on the defaults.
    using propagate_on_container_copy_assignment = std::false_type;
    using propagate_on_container_move_assignment = std::false_type;
    using propagate_on_container_swap            = std::false_type;
    */

    ObjBase* obj {nullptr};

    DeclAlloc() = default;

    explicit DeclAlloc(ObjBase* obj) noexcept : obj{obj} {}

    // Used for rebind to AllocatorTraits
    template<class U>
    DeclAlloc(const DeclAlloc<U>& other) noexcept : obj{other.obj} {}


    /*
    // Not there.
    template<class U>
    DeclAlloc& operator=(const DeclAlloc<T> other) {
        obj = other.obj;
        return *this;
    }
    */

    /*[[nodiscard]]*/ T* allocate(std::size_t);

    void deallocate(T*, std::size_t) noexcept;

    void deallocate(T* p) {
        assert("DeclAlloc::deallocate Unused" && 0);
    }

    template<class U>
    bool operator==(const DeclAlloc<U>& other) const noexcept {
        return obj == other.obj;
    }

    template<class U>
    bool operator!=(const DeclAlloc <U>& other) const noexcept {
        return obj != other.obj;
    }

};



using DeclString = std::basic_string<char, std::char_traits<char>, DeclAlloc<char>>;

std::string escaped(const DeclString& s) {
  std::string out = "\"";
  for (unsigned char c : s) {
    switch (c) {
      case '\n': out += "\\n";  break;
      case '\t': out += "\\t";  break;
      case '\r': out += "\\r";  break;
      case '"':  out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      default:
        if (c < 32 || c >= 127) {
          char buf[5];
          std::snprintf(buf, sizeof buf, "\\%03o", c); // octal, e.g. \001
          out += buf;
        } else {
          out += static_cast<char>(c);
        }
    }
  }
  return out + "\"";
}

}

namespace DeclExceptions {

    // OK TOO. However, we won't use this as we always catch in Decl so we don't need to inherit from the built-in std::exception
    class Exception : public std::exception {
        public:

        std::string message;

        Exception() {}

        Exception(const std::string& message) : message{message} {
        }

        virtual ~Exception() noexcept {}

        virtual const char* what() const noexcept {
            return message.c_str();
        }

    };

/*
    class Exception {
        public:

        DeclString message;

        Exception() {}

        Exception(const DeclString& message) : message{message} {
        }

        ~Exception() noexcept {}

        const char* what() const noexcept {
            return message.c_str();
        }
    };
*/

/*
        TODO: IF NEEDED:

        virtual ~Exception() noexcept {}

        virtual const char* what() const noexcept {
            return message.c_str();
        }

*/

    class RuntimeException : public Exception {

        public:
        RuntimeException() = delete;


        RuntimeException(const std::string& message) : Exception(message) {

        }
    };


    class IndexException : public Exception {
        public:

        IndexException() = delete;


        IndexException(const std::string& message) : Exception(message) {
        }

    };

    class HashingRuntimeException : public Exception {
        public:

        HashingRuntimeException() = delete;


        HashingRuntimeException(const std::string& message) : Exception(message) {
        }

    };

    class AssertionError : public Exception {

        public:
        AssertionError() = delete;


        AssertionError(const std::string& message) : Exception(message) {

        }
    };

}



// Hash Table Utilities Requirements | Declarations
template<>
struct std::hash<DeclAPI::Value>
{
    std::size_t operator()(const DeclAPI::Value& s) const noexcept;
};

namespace DeclAPI
{
    using namespace AstParser;


    using namespace DeclExceptions;


    enum class ValueType
    {
        Boolean,
        Number,
        String,
        FunctionBind,
        Function,
        Null,
        Array,
        HashTable,
        Namespace,
        Lambda,

        ByteCodeSectionFunc,
    };

    #define obj_cast reinterpret_cast
    // #define obj_cast dynamic_cast


    class CustomMemoryManagement;

    template<class T>
    class _Context;

    using Context = _Context<CustomMemoryManagement>;


    class RefCount {

        public:

        RefCount() {
            // ref_c = 0;
        }

        RefCount(RefCount&& other) noexcept : ref_c{other.ref_c} {
            // Swap, essentially
            other.ref_c = 0;
        }

        RefCount(const RefCount& other) : ref_c{other.ref_c} {
        }

        void inc_ref() {
            ref_c++;
        }

        void dec_ref() {
            ref_c--;
        }

        size_t ref_count() const {
            return ref_c;
        }

        private:
            // TODO: thread-safe Atomic
            size_t ref_c {0};
    };

    class ObjBase : public RefCount {

        public:

        Context* context {nullptr};

        void* container_ref {nullptr};

        ObjBase() = default;

        void attach_context(Context* context) {
            this->context = context;
        }

        ObjBase* get_obj_address() {
            return this;
        }

        virtual ~ObjBase() {

        }

    };

    class SharedPtr {
        public:

        SharedPtr() = default;


        SharedPtr(SharedPtr&& other) noexcept : ptr{other.ptr} {
            // Swap, essentially
            other.ptr = nullptr;
        }

        SharedPtr(const SharedPtr& other) : ptr{other.ptr} {
            if(ptr != nullptr) {
                ptr->inc_ref();
            }
        }

        explicit SharedPtr(ObjBase* obj) {
            // assert(obj != nullptr);

            // NOTE: SAFETY CHECK
            if(obj != nullptr) {
                obj->inc_ref();
                ptr = obj;
            }

            // ptr = obj;
        }


        SharedPtr& operator=(const SharedPtr& other) {

            if(this == &other) {
                return *this;
            }

            // release_ref_obj_base();
            release_ref();

            ptr = other.ptr;

            if(ptr != nullptr) {
                ptr->inc_ref();
            }

            return *this;

        }

        SharedPtr& operator=(SharedPtr&& other) noexcept {

            // NOTE: MIGHT NOT NEEDED SINCE DECL WON'T ALLOW, AT COMPILE TIME: RVALUE = RVALUE, ONLY LVALUE = RVALUE e.g. makeArray() = makeArray()
            // NOTE: STOPPED BY THE COMPILER ANYWAY
            // tests/api/main.cpp:361:21: error: moving ‘arr’ of type ‘DeclAPI::SharedPtr’ to itself [-Werror=self-move]
            //  361 |                 arr = std::move(arr);
            if(this == &other) {
                return *this;
            }


            // release_ref_obj_base();
            release_ref();

            ptr = other.ptr;
            other.ptr = nullptr;

            return *this;

        }

        inline void release_ref();

        inline void release_ref_and_nullify();


        ObjBase* get_ptr() const {
            return ptr;
        }


        // void release_ref_obj_base() {
            // release_ref<ObjBase>();
        // }


        ~SharedPtr() {
            release_ref_and_nullify();
        }

        private:
            ObjBase* ptr { nullptr };


    };


    inline void SharedPtr::release_ref_and_nullify()
    {
        release_ref();
        ptr = nullptr;

    }

template<class T>
T* DeclAlloc<T>::allocate(std::size_t n)
{
    if (n > std::numeric_limits<std::size_t>::max() / sizeof(T)) {
        throw std::bad_array_new_length();

    }

    if ( T* p = static_cast<T*>(::operator new(n * sizeof(T))) ) // p != nullptr
    {

        assert(obj != nullptr);

        obj->container_ref = p;

        return p;
    }

    throw std::bad_alloc();

}

template<class T>
void DeclAlloc<T>::deallocate(T* p, std::size_t /* n = 0 */) noexcept
{
    assert(obj != nullptr);

    ::operator delete(p);
}


    /*
    struct MemoryBlock {
        ObjBase* obj { nullptr };
        bool marked { false };

        MemoryBlock(ObjBase* obj, bool marked) : obj {obj}, marked {marked} {}
    };
    */
   /*
    struct FastPointerHash {

        // Replaces Fibonacci multiply with fast bitmask
        using hash_policy = ska::power_of_two_hash_policy; 

        std::size_t operator()(const void* p) const noexcept {

            // std::cout << "SplitMix64" << std::endl;

            // SplitMix64 : Mixing the bits
            std::uintptr_t x = reinterpret_cast<std::uintptr_t>(p);
            x ^= x >> 33;
            x *= 0xff51afd7ed558ccdULL;
            x ^= x >> 33;
            return static_cast<std::size_t>(x);
        }

    };
   */

    // By default, these containers natively support 64-bit indexing.

    using blocks_map = ska::flat_hash_set<obj_pointer_type>; // , FastPointerHash>;
    // using blocks_map = std::unordered_set<obj_pointer_type>;
    static blocks_map decl_blocks;


    #ifdef DECL_CYCLE_COLLECT
    // Automatic Cleanup of the Leaked memory/pointers
    static bool start_clean_up = false;
    #endif

    // Empty Class Design by default and by design. However, adding members,etc is OK but that increases the sizeof Context, of course.
    struct CustomMemoryManagement {

        CustomMemoryManagement() = default;


        #ifndef DECL_CYCLE_COLLECT
        template<class T, class... Args>
        inline T* custom_new(Args&&... args) const {
            return new T(std::forward<Args>(args)...); // Default

            /*
            {
                ObjBase *obj = reinterpret_cast<ObjBase*>(
                new(::operator new(sizeof(T))) T(std::forward<Args>(args)...));

                return reinterpret_cast<T*>(
                    obj
                );
            }
            */


            /*
            MemoryBlock* mem_block = new MemoryBlock();
            ObjBase* obj = new T(std::forward<Args>(args)...);

            mem_block->obj = obj;

            std::cout << "custom_new: " << mem_block->obj << std::endl;

            return reinterpret_cast<T*> (
                mem_block->obj
            );
            */
        }


        // This delete is only called when the ref_count reaches zero anyway so we should be fine.
        template<class T>
        inline void custom_delete(T* rawMemory) const {
            delete rawMemory; // Default

            /*
            {
                rawMemory->~T();

                ::operator delete(rawMemory);
            }
            */
        }

        static void cycle_collect() {
            assert("Cycle Collector is disabled. Please, rebuild Decl." && 0);
        }

        #else

    template<class T, class... Args>
    inline T* custom_new(Args&&... args) const {

        T* obj = new T(std::forward<Args>(args)...);
        // std::cout << "custom_new: " << obj << std::endl;


        decl_blocks.insert(
            block_cast(
                obj
            )
        );

        return obj;
    }

    // We only hit this function when the ref_count reaches zero so we are safe to erase it from the blocks.
    template<class T>
    inline void custom_delete(T* obj) const {
        // NOTE: T* must be an instance of ObjBase*

        decl_blocks.erase(
            block_cast(
                obj
            )
        );

        delete obj;
        
    }


        static bool is_marked(ObjBase* obj) {
            auto it = decl_blocks.find(block_cast(obj));

            if(it == decl_blocks.end()) { // This means it is cleaned up and released.
                return true;
            }

            return false;

        }

        static void erase_and_iterate() {
            // the return value is a type that can be converted to an iterator
            // the reason for doing this is that it's not free to find the
            // iterator pointing at the next element. if you care about the
            // next iterator, turn the return value into an iterator
            // convertible_to_iterator erase(const_iterator to_erase)
            // The comment above, by Skarupke, describes the problem of iterating over the open-addressing set while erasing its own entries at random, which results in skipping entries at random as well.
            /*
                Erasing while iterating: blocks.erase(*start) then start++. Skarupke's hash maps are open-addressing tables, and an erase can shift other elements around, so the iterator may skip entries, revisit them or read something that was moved.
            */
            // This solution ensures we don't skip over entries by revisiting them until the skarupke set is empty.

            // std::cout << "START: cycle_collect()" << std::endl;
            // std::cout << "blocks.size(): " << blocks.size() << std::endl;

            while(decl_blocks.size() != 0) {

                for(auto start = decl_blocks.begin(); start != decl_blocks.end(); start++) {

                    ObjBase* obj = reinterpret_cast<ObjBase*>(
                        *start
                        // start.current->value
                    );


                    /*
                        // Drop the ref count down to zero
                        while(obj->ref_count() != 0) {
                            obj->dec_ref();
                        }
                    */

                    // custom_delete(obj);

                    decl_blocks.erase(*start);

                    delete obj;

                }
            }


            // std::cout << "blocks.size(): " << blocks.size() << std::endl;
            // std::cout << "END: cycle_collect()" << std::endl;

        }


        static void copy_and_iterate() {


            // std::cout << "START: cycle_collect()" << std::endl;
            // std::cout << "blocks.size(): " << blocks.size() << std::endl;

            
            std::vector<obj_pointer_type> blocks_iter;
            blocks_iter.reserve(decl_blocks.size());

            for(auto start = decl_blocks.begin(); start != decl_blocks.end(); start++) {
                blocks_iter.push_back(*start);
            }

            // for(auto start = blocks.begin(); start != blocks.end(); start++) {
            for(auto start = blocks_iter.begin(); start != blocks_iter.end(); start++) {

                ObjBase* obj = reinterpret_cast<ObjBase*>(
                    // start.current->value
                    *start
                );

                // std::cout << blocks.size() << std::endl;

                    /*
                    // Drop the ref count down to zero
                    while(obj->ref_count() != 0) {
                        obj->dec_ref();
                    }
                    */

                    // custom_delete(obj);

                    /*
                    // erase already performs the look-up and it no entry was erased, returns 0.
                    if(is_marked(obj)) {
                        continue;
                    }
                    blocks.erase(*start);
                    delete obj;
                    */

                    /*
                    // NOT NEEED WITH NO RAII TRIGGER of delete obj; The ::clear below will do.
                    bool is_marked = decl_blocks.erase(*start) == 0;

                    if(is_marked) {
                        continue;
                    }
                    */

                    void* container_ref = obj->container_ref;

                    /*
                    assert(
                        container_ref != nullptr
                    );
                    */
                    // NOTE: WILL BE NULL FOR OBJ_FUNCTION and empty objects like namespace() since there is no allocation, no container_ref will be assigned. Only upon a DeclAllocate::allocate allocation.
                    if(
                        container_ref != nullptr
                    ) {
                        // Clean up the Object Container Reference first if available.
                        ::operator delete (container_ref);

                    }


                    // With the the objected nested 20000+, and 200000+ deep, we are facing heap and stack overflows since the destructors (~Value()) are invoked recurively based on the nested values (RAII problem of circular references).
                    ::operator delete (obj);

                    // delete obj; // This invokes the RAII cleanup and (recursion) stack overflow (~Value() function call) in the long run (deeply nested (and circular) structures): obj->~ObjBase() + ::operator delete (obj)

            }

            // std::cout << "blocks.size(): " << blocks.size() << std::endl;
            // std::cout << "END: cycle_collect()" << std::endl;
        }


        // There is no (periodic or of the like) cycle collector in Decl for the time being
        // The self-reference (circular) objects are just gonna keep hanging until the program exists and clears them all up by calling this function.
        static void cycle_collect() {
            // ~A() drops B's refcount to 0 and frees B, so destroying B first results in Invalid Address Access because A ends up with the freed/dangling pointer. Separately, that's also why custom_delete marks it true.
            // This prevents UB given the following:
            // A (3) -> B (1):
            // ~A(0) -> B(0) droped to zero by A, and B is released and marked true
    
            // std::cout << "START: cycle_collect()" << std::endl;
            // std::cout << "blocks.size(): " << blocks.size() << std::endl;

            start_clean_up = true;

            copy_and_iterate();


            // std::cout << "blocks.size(): " << blocks.size() << std::endl;
            // std::cout << "END: cycle_collect()" << std::endl;

            start_clean_up = false;


            // TODO: Decision to make: Do we clean up after this?
            // This is OK (for now) since this is a global cleanup
            decl_blocks.clear();

        }

        // Cycle Collector for circular references for the Reference Counting Implementation
        // Should be declared BEFORE Context since C++ RAII invokes destructors in the reverse order of which the variable are declared.
        // It is recommended that this defined at the TOP level of the main function or, optimally, the global top level.
        // The following statement is not true but it is good for documentation of my sheer stupidity: However, due to the gcc sanitizer detected leaks when this guard is not declarated at the main (function) level:
        // static CycleCollectGuard collect_guard;
        struct CycleCollectGuard {

            void(*cycle_collect)() {nullptr};

            CycleCollectGuard() {
                cycle_collect = CustomMemoryManagement::cycle_collect;

                // Reserve a number of decl_blocks to avoid (multiply) re-hashing early in the program.
                // decl_blocks.reserve(1000);

            }

            ~CycleCollectGuard() {

                std::cout << "Cycle_collect Starting ..." << std::endl;

                std::cout << 
                    (decl_blocks.size()) << " object/objects still reacheable - not cleaned up by reference counting."
                    << std::endl;

                cycle_collect();
                std::cout << "\033[33;41m";
                std::cout << "Warning: This program has been run with the DECL_CYCLE_COLLECT ON.";
                std::cout << "\033[0m\n";

                assert(
                    decl_blocks.size() == 0
                );
            }
        };


        #endif

    };


    class FunctionBind;
    class ObjArray;
    class ObjHashTable;
    class ObjFunction;
    class ObjString;
    class ObjNamespace;
    class ObjLambda;


    using String = std::string;

    class Number;
    class Value;



    // typedef double num_type;
    using num_type = double;

    /*
    // NOTE:
    initializer_list is used for source-2-source (C++) as it is much more efficient being on stack.
    const vector& must be used when evaluating Decl via a virtual machine or similar runtime evaluation.
    The point being is none of the unit tests crash in either case since a vector allows the initializer list constructor.
    As a result, this allows for great compatibility between the two use cases: runtime args vs compile time (source-2-source C++) args.
    */
    #ifdef DECLS2S
    using func_args = std::initializer_list<Value>;
    #else
    using func_args = const std::vector<Value>&;
    #endif




    class Boolean {
        public:

        bool _bool { false };


        explicit Boolean() {}
        explicit Boolean(bool _bool) : _bool{_bool} {}



        Boolean(const Boolean& other) : _bool{other._bool} {}

    };

    class Number {

        public:
        num_type n {0};

        // NOTE: ALL CONSTRUCTORS OF PRIMITIVES MUST BE EXPLICIT
        explicit Number() {}

        explicit Number(num_type n): n{n} {}

        Number(const Number& other) : n{other.n} {}

        // NOTE: Move Semantics for primivites are always treated as COPY
        /*
        Number(Number&& other) : n{other.n} {
            other.n = 0;
        }

        Number& operator=(Number&& other) {

            n = other.n;
            other.n = 0;

            return *this;
        }
        */

        Number& operator=(const Number& other) {

            n = other.n;

            return *this;
        }

        Number plus(const Number& other) const {
            return Number(n + other.n);
        }

        Number multiply(const Number& other) const {
            return Number(n * other.n);
        }


    };


        /*
    class String : public DeclString {

        // public:
        DeclString _str;

        String() = default;

        String(const char c) : _str{c} {};

        String(DeclString&& str) : _str{std::move(str)} {};
        String(const DeclString& str) : _str{str} {};

        const DeclString& get_base_string() const {
            return *this;
        }

    };

    */

    /*
        // Naming Convention Rules:

        // These are used for Implicit/Scalar Conversion to the respective Value

        // ObjArray - class that inherits ObjBase
        // Array - class that is a wrapper of the said ObjArray -> SharedArray (makeSharedArray)

        // makeObjArray - making of the Array ObjBase - Pointer
        // makeSharedArray - making of SharedArray
        // makeArray - making of the SharedArray Wrapper picked up by Value

    */

    #define DEFINE_OBJ_WRAPPER(CLASS) class CLASS { \
            public: \
            SharedPtr obj; \
            CLASS() {} \
            CLASS(SharedPtr&& shared_obj) noexcept : obj{std::move(shared_obj)} {} \
            CLASS(const SharedPtr& shared_obj) : obj{shared_obj} {} \
            CLASS(CLASS&& other) { \
                *this = std::move(other); \
            } \
            CLASS(const CLASS& other) { \
                *this = other; \
            } \
            CLASS& operator=(const CLASS& other) { \
                obj = other.obj; \
                return *this; \
            } \
            CLASS& operator=(CLASS&& other) noexcept { \
                obj = std::move(other.obj); \
                return *this; \
            } \
            ~CLASS() { } \
        }; \

    namespace ObjWrapper {
        // This ObjWrapper is made for the purpose of optimizing out the jump table overhead when making an Object that's an rvalue in the code. Just like with Number, String, and Boolean.
        // Based on the note:
        // TODO MUST: In order to, in some cases, avoid the jump table overhead, implement operator=(SharedPtr&&) optimization, (and operator=(Array*) more or less but that won't work for Array* since our Array will be hanging as rvalue if NOT USED where it can live on)
        // We can't have Array* or similar since the value will be left hanging in some cases so if we wrap it into the specialized class as SharedPtr, not only do we exactly know which type it is without the enum but also its destructor will be called upon its lifetime ending.
        // Via implicit Value constructors, these are used in order to determine the type of Value once it is (std::moved as rvalue) onto (class Value).
        // See Value(Array&&) and the rest below.
        // This approach also optimizes out the jump table of the Value union class for built-in operators for literal constants such as plus(Array, Array), plus(Number, Number), plus(String, String), plus(String, Value), plus(Value, String)

        /*
        class Array {
            public:
            SharedPtr arr;

            Array(const SharedPtr& shared_arr) : arr{shared_arr} {}

            Array(SharedPtr&& shared_arr) : arr{std::move(shared_arr)} {}

            Array(Array&& other) {
                *this = std::move(other);
            }

            Array(const Array& other) {
                *this = other;
            }

            Array& operator=(const Array& other) {
                arr = other.arr;
                return *this;
            }

            Array& operator=(Array&& other) {
                arr = std::move(other.arr);
                return *this;
            }

            ~Array() {

            }

        };
        */

        // These are used for Implicit/Scalar Conversion to the respective Value
        DEFINE_OBJ_WRAPPER(StringWrapper)
        DEFINE_OBJ_WRAPPER(Array)
        DEFINE_OBJ_WRAPPER(HashTable)
        DEFINE_OBJ_WRAPPER(Namespace)
        DEFINE_OBJ_WRAPPER(Lambda)

        class Null {
            public:
            Null() = default;
        };

    }


    using bind_function_type = Value(*)(const char*, ObjBase*, func_args);

    class FunctionBind {
        public:
        // CallBack Function
        bind_function_type function_bind_p {nullptr};
        // Bound Object
        // NOTE: Making sure to treat it as the shared object as function bindings can go out of scope as well.
        SharedPtr obj; // {SharedPtr(nullptr)};



        FunctionBind() {
            function_bind_p = nullptr;
        }

        /*
        FunctionBind(const SharedPtr& obj) {
            this->obj = obj;
        }

        FunctionBind(SharedPtr&& obj) {
            this->obj = std::move(obj);
        }

        FunctionBind(bind_function_type func_ptr) {
            this->function_bind_p = func_ptr;
        }
        */

        FunctionBind(const SharedPtr& shared_ptr, bind_function_type func_ptr) : 
        function_bind_p{func_ptr} ,
        obj {shared_ptr}
        {
        }

        FunctionBind(const FunctionBind& function_bind) : 
            function_bind_p{function_bind.function_bind_p} ,
            obj{function_bind.obj}
            {}

        // TODO: function_bind_p nullptr swap for the move?
        FunctionBind(FunctionBind&& function_bind) noexcept
            :
            function_bind_p{function_bind.function_bind_p},
            obj{std::move(function_bind.obj)}

        {
            function_bind.function_bind_p = nullptr;

            // function_bind_p = std::move(function_bind.function_bind_p);
            // assert(this!=nullptr);
            // assert(function_bind_p != nullptr);
            // assert(function_bind.function_bind_p != nullptr);

            /*
            #ifdef DECL_API_IGNORE_UNINIT
            #pragma GCC diagnostic push
            #pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
            // function_bind_p = nullptr;
            obj = std::move(function_bind.obj);
            this->function_bind_p = std::move(function_bind.function_bind_p);
            function_bind.function_bind_p = nullptr;

            // if(function_bind.function_bind_p != nullptr) {
            // }
            #pragma GCC diagnostic pop
            #else
            obj = std::move(function_bind.obj);
            this->function_bind_p = function_bind.function_bind_p;
            function_bind.function_bind_p = nullptr;
            #endif
            */
        }

        FunctionBind&operator=(const FunctionBind& function_bind) {
            obj = function_bind.obj;
            function_bind_p = function_bind.function_bind_p;
            return *this;
        }

        FunctionBind&operator=(FunctionBind&& function_bind) {
            obj = std::move(function_bind.obj);
            function_bind_p = function_bind.function_bind_p;

            function_bind.function_bind_p = nullptr;
            return *this;
        }


        inline Value invoke(const char*, func_args) const __attribute__((always_inline));


        ~FunctionBind() {
            // function_bind_p = nullptr;

        }

    };


    using namespace ObjWrapper;

// NOTE: MAKING SURE THESE ARE DENSELY PACKED FOR THE SWITCH CASE
#define PRIMITIVE_VALUES_SWITCH_CASE \
    case ValueType::Boolean:         \
    case ValueType::Number:          \
    case ValueType::String:          \
    case ValueType::Null

    class Value {

        public:

            /* Largest to smallest */
            union {
                // void* _null;
                Boolean boolean;
                Number num;
                // String str;
                SharedPtr obj;

                ObjFunction* func;

                FunctionBind function_bind;

                ByteCodeGenerator::ByteCodeSection* func_section; // Weak pointer reference is OK here

                // NOT NEEDED - WE MOVED ONTO the ObjAstRuntime* functionality
                // void* ast_func_def; // weak pointer reference for the Function definition AST Node
            };

            ValueType type { ValueType::Null };



            Value() {
                // type = ValueType::Null;
                // _null = nullptr;
                // NOTE: Might result in UNINITIALIZED VALUE UNION? With only (ValueType type) being assigned?
            }




            inline Value(const Value& value);
            inline Value(Value&&) noexcept;

            // NOTE: Constructors for Value Primitives are needed for implicit creation
            // NOTE that these implicit constructors are always of rvalue since once you store a primitive into a Value, it is always of (class Value).
            // Also see Value& operator=(Number&&) below.
            inline Value(Boolean&& _boolean);

            inline Value(Number&& number);

            inline Value(Array&&);
            inline Value(HashTable&&);

            inline Value(Null&&);

            inline Value(StringWrapper&&);

            inline Value(FunctionBind&&);

            inline Value(ObjFunction*);

            inline Value(Namespace&&);

            inline Value(Lambda&&);

            inline Value(ByteCodeGenerator::ByteCodeSection*);


            inline Value& operator=(Value&& rvalue) noexcept;
            inline Value& operator=(const Value& lvalue);


            // START: COMPILE-TIME OPTIMIZATIONS
            inline Value& operator=(Boolean&&);
            inline Value& operator=(Number&&);
            inline Value& operator=(Array&&);
            // END: COMPILE-TIME OPTIMIZATIONS


            // C++ HashTable Requirement for key matching
            bool operator==(const Value&) const;


            // START: DIRECT UNION GET AND CAST. This is represented by the underscore (_) in the function naming convention
            // THESE ARE USED IN COMBINATION OF A SWITCH CASE OR IF STATEMENT CHECK. THIS IS USED SO THAT WE DON'T DO DOUBLE CHECK (JNE OR JMP) IF NOT NECESSARY
            // NOTE: THIS IS UNSAFE AND WILL GENERATE A COMPILE-TIME ERROR IF NOT USED IN COMBINATION OF A SWITCH CASE OR IF STATEMENT CHECK. THIS IS USED SO THAT WE DON'T DO DOUBLE CHECK (JNE OR JMP) IF NOT NECESSARY
            inline Number _cast_num() const {
                return num;
            }

            inline Boolean _cast_boolean() const {
                return boolean;
            }


            inline ObjArray* _cast_array_ptr() const;

            inline ObjString* _cast_string_ptr() const;
            inline ObjNamespace* _cast_namespace_ptr() const;

            // END: DIRECT UNION GET AND CAST



            // START: SAFE GET - THERE IS NO SWITCH CASE OR NECESSARY CHECK
            inline Boolean get_boolean() const {
                // NOTE: THIS CHECK (ASSERTION OR THROW) IS REQUIRED. OTHERWISE, WE GET COMPILE TIME ERROR THAT THE ANONYMOUS UNION MAY BE UNINITIALIZED
                // TODO: MAYBE throw?
                // See for example, https://github.com/nlohmann/json/blob/develop/include/nlohmann/json.hpp#L1433 or https://github.com/nlohmann/json/blob/develop/include/nlohmann/json.hpp#L1944
                // TRY COMMENTING THIS OUT AND RUNNING THE TESTS AND YOU WILL SEE THE OUTPUT
                assert(type == ValueType::Boolean);
                return boolean;
            }

            inline Number get_num() const {
                // NOTE: THIS CHECK (ASSERTION OR THROW) IS REQUIRED. OTHERWISE, WE GET COMPILE TIME ERROR THAT THE ANONYMOUS UNION MAY BE UNINITIALIZED
                // TODO: MAYBE throw?
                assert(type == ValueType::Number);
                return num;
            }
            // END: SAFE GET - THERE IS NO SWITCH CASE OR NECESSARY CHECK


            void destroy_value() {
                switch(type) {
                    // NOTE: We are leaving these any other enums out and enforcing to (default case) since it is a conditional jump (CMP + JA) and it is considered to be faster if we leave those out. Since the compiler always generates a jump table with CMP+JA before the enum JMP.
                    // For more, see: https://github.com/BeAllAround/S2S-Compilers-Blog-Series/blob/main/SWITCH_CASE.md#out-of-bounds-benchmark
                    // However, we will be using _BRANCH_UNREACHABLE() to eliminate this concern
                   /*
                   case ValueType::Boolean: {
                    boolean.~Boolean();
                   }
                   */
                  /*
                    PRIMITIVE_VALUES_SWITCH_CASE: {
                        return;
                    }
                  */
                    case ValueType::Array:
                    case ValueType::HashTable:
                    case ValueType::String:
                    case ValueType::Namespace:
                    case ValueType::Lambda:
                    {

                        obj.release_ref_and_nullify();

                        /*
                        #ifdef DECL_VALUE_SAFETY_CHECK
                        assert(obj.get_ptr() == nullptr);
                        #endif
                        */

                        // type = ValueType::Null; // Mark the cleanup value as Null?

                        return;
                    }
                    case ValueType::FunctionBind: {
                        function_bind.~FunctionBind();
                        // type = ValueType::Null; // Mark the cleanup value as Null?
                        return;
                    }
                    default: {
                        // type = ValueType::Null; // Mark the cleanup value as Null?
                        // _BRANCH_UNREACHABLE();
                        // break;
                        return;
                    }
                }
                return;
            }

            ~Value() {
                destroy_value();
            }


            // NOTE: While we can do something like this, it is not necessary since all of the members are public. Perhaps, down the line, this changes.
            // friend Value plus(Value&&, Value&&);
    };


    using OsStream = std::ostream;

    Value printValue(OsStream&, const Value&, bool is_escaped = false);
    Value printValues(OsStream&, func_args);

    Value printValueLn(OsStream&, const Value&);

    String ValueToStdString(const Value&);



    inline Value FunctionBind::invoke(const char* message, func_args args) const {
        return function_bind_p(message, obj.get_ptr(), args);
    }

    // Primitives:
    // makeNumber(), makeBoolean()
    // Objects:
    // makeString(), makeValueArray(), makeValueHashTable(), etc. THIS IS DUE TO THE FACT ObjBase doesn't hold the obj_type so makeSharedArray() or similar won't be possible since we need to determine the object type in order to apply operations such as plus, get_attr, etc.
    // Hopefully, this is improved and refactored at some point
    /// UPDATE: This is resolved with the ObjWrapper namespace. See above.

    Number makeNumber(num_type);
    Boolean makeBoolean(bool);

    Null makeNull();


    using array_container = std::vector<Value, DeclAlloc<Value>>;

    class ObjArray : public ObjBase {

        protected:
            // Rule by Design
            // All containers must be protected so that it is guareeted that we prevent any copying or moving them at compile time.
            // This is done by design - see the deleted moves and copies below.
            array_container arr;

        public:
        /* NOTE: In the beginning, there was an idea to use global Context* in order to avoid Context* member alignment of each instance. However, this does become difficult to maintain and error and bug-prone. */
        // Context* context {nullptr};

        ObjArray() : ObjBase(), arr {DeclAlloc<Value>(this)}
        {
        }


        Value push(const Value& item) {
            arr.push_back(item);
            return makeNull(); // return null;
        }

        Value pop() {
            Value pop_and_return_val = std::move(arr.back());
            arr.pop_back();
            return pop_and_return_val;
        }



        // NOTE: AT IS ALWAYS RVALUE -> NEVER LVALUE SINCE WE ARE USING REFERENCE COUNTING SO HEAVY OBJECTS WILL NEVER BE DEEPLY COPIED OTHER THAN THE PRIMITIVE TYPES, WHICH IS OK
        // THIS IS ESSENTIALLY "SUBSCRIPT_GET", and "SUBSCRIPT_STORE" IS ALWAYS EXPLICIT FOR PERFORMANCE-PURPOSES - WE DON'T WANT DOUBLE HASH KEY LOOKUP FOR EXAMPLE
        Value at(size_t i) {
            return arr.at(i);
        }

        size_t size() {
            return arr.size();
        }

        void reserve(size_t n) {
            arr.reserve(n);
        }

        void insert(size_t index, const Value& value) {
            arr[index] = value;
        }

        // Even though it is a copy - it is OK since it is cheap and is defined in the DeclAlloc.
        DeclAlloc<Value> get_allocator() const {
            return arr.get_allocator();
        }

        /*
        const array_container* get_container() const {
            return &arr;
        }
        */

        // Due to the reference counting mechanism, these Objects are never moved, or copied by design.
        ObjArray(const ObjArray&)            = delete;
        ObjArray& operator=(const ObjArray&) = delete;
        ObjArray(ObjArray&&)                 = delete;
        ObjArray& operator=(ObjArray&&)      = delete;


        ~ObjArray() {

            /*
            for(auto start = arr.begin(); start != arr.end(); start++) {
                start->~Value();
            }
            */

        }


    };

    template<class K, class V>
    using hash_map = ska::flat_hash_map<K, V>;

    template<class K, class V>
    // With No skarupke, THERE IS NO "MAY BE UNINITIALIZED" : (sherwood_v3_entry)->value
    // TODO: Look for other hash_table, set implementations?
    // using hash_map = std::unordered_map<K, V>;
    // using hash_map = ska::flat_hash_map<K, V>;

    using obj_hash_map = ska::flat_hash_map<
        K,
        V,
        std::hash<K>,
        std::equal_to<K>,
        DeclAlloc< std::pair<K, V> >
        >;

    using namespace_look_up_table = obj_hash_map<size_t, Value>;

    class ObjNamespace : public ObjBase {

        protected:
            namespace_look_up_table namespace_table;

        public:

        // TODO: Add the namespace Metadata such as "struct Metadata { const char* name {nullptr}; };"

        ObjNamespace() : 
            ObjBase(),
                namespace_table{DeclAlloc<std::pair<size_t, Value>>(this)}
        {
        }


        void insert(size_t key, const Value& value) {
            namespace_table[key] = value;
        }

        namespace_look_up_table::iterator find(size_t key) {
            return namespace_table.find(key);
        }

        namespace_look_up_table::iterator end() {
            return namespace_table.end();
        }

        // Due to the reference counting mechanism, these Objects are never moved, or copied by design.
        ObjNamespace(const ObjNamespace&)            = delete;
        ObjNamespace& operator=(const ObjNamespace&) = delete;
        ObjNamespace(ObjNamespace&&)                 = delete;
        ObjNamespace& operator=(ObjNamespace&&)      = delete;

        ~ObjNamespace() {
            /*
            for(auto start = namespace_table.begin(); start != namespace_table.end(); start++) {
                start->second.~Value();
            }
            */
        }


    };


    // using hash_table_container = obj_hash_map<DeclString, Value>;
    using hash_table_container = obj_hash_map<Value, Value>;

    class ObjHashTable : public ObjBase {
        protected:
            hash_table_container hash_table;

        public:
            /* NOTE: In the beginning, there was an idea to use global Context* in order to avoid Context* member alignment of each instance. However, this does become difficult to maintain and error and bug-prone. */
            // Context* context {nullptr};

            ObjHashTable() : 
                ObjBase(),
                    hash_table {DeclAlloc<std::pair<Value, Value>>(this)}
            {
            }


            Value& insert(const Value& key, const Value& value) {
                return hash_table[key] = value;
            }

            Value get_value(const Value& key) {
                hash_table_container::iterator found = hash_table.find(key);

                // Making sure it does not insert a default-constructed entry whenever the key does not exist.
                // This is the case because these are two entirely separate operations in order to avoid double lookup problem and creating an in-memory place holder entry, that is non-existent.
                // This is a widely known issue of C++ operator[] for hash table implementations
                if(found != hash_table.end()) {
                    return found->second;
                }

                return makeNull();
            }

            size_t size() {
                return hash_table.size();
            }


            hash_table_container::iterator begin() {
                return hash_table.begin();
            }

            hash_table_container::iterator end() {
                return hash_table.end();
            }

            // Due to the reference counting mechanism, these Objects are never moved, or copied by design - only their pointers (if that's even needed).
            ObjHashTable(const ObjHashTable&)            = delete;
            ObjHashTable& operator=(const ObjHashTable&) = delete;
            ObjHashTable(ObjHashTable&&)                 = delete;
            ObjHashTable& operator=(ObjHashTable&&)      = delete;

            ~ObjHashTable() {

            }

    };

    class ObjString : public ObjBase {
        protected:
            DeclString str;

        public:

        // Context* context {nullptr};

        ObjString() : ObjBase(), str(DeclAlloc<char>(this))
        {}

        ObjString(const String& _str) : str(_str.data(), _str.size(), DeclAlloc<char>(this))
        {}

        ObjString(const DeclString& _str) : str(_str.data(), _str.size(), DeclAlloc<char>(this))
        {}


       const DeclString& base_string() const {
            return str;
        }


        size_t size() {
            return str.size();
        }

        DeclAlloc<Value> get_allocator() const {
            return str.get_allocator();
        }


        void append(const DeclString& s) {
            str.append(s);
        }

        void append(const char c) {
            str.push_back(c);
        }



        // Due to the reference counting mechanism, these Objects are never moved, or copied by design.
        ObjString(const ObjString&)            = delete;
        ObjString& operator=(const ObjString&) = delete;
        ObjString(ObjString&&)                 = delete;
        ObjString& operator=(ObjString&&)      = delete;

        ~ObjString() {

        }

    };

    using container_of_captures = obj_hash_map<size_t, Value>;

    class ObjLambda : public ObjBase {
        protected:
            // Snapshot of captures
            container_of_captures captures;
            ByteCodeGenerator::ByteCodeSection* lambda_section {nullptr};

        public:
            /* NOTE: In the beginning, there was an idea to use global Context* in order to avoid Context* member alignment of each instance. However, this does become difficult to maintain and error and bug-prone. */
            // Context* context {nullptr};

            ObjLambda(ByteCodeGenerator::ByteCodeSection* lambda_section) : 
                ObjBase(),
                    captures {DeclAlloc<std::pair<size_t, Value>>(this)}
            {
                this->lambda_section = lambda_section;
            }


            Value& insert(size_t key, const Value& value) {
                return captures[key] = value;
            }

            container_of_captures::iterator begin() {
                return captures.begin();
            }

            container_of_captures::iterator end() {
                return captures.end();
            }

            ByteCodeGenerator::ByteCodeSection* get_lambda_section() const {
                return lambda_section;
            }

            // Due to the reference counting mechanism, these Objects are never moved, or copied by design - only their pointers (if that's even needed).
            ObjLambda(const ObjLambda&)            = delete;
            ObjLambda& operator=(const ObjLambda&) = delete;
            ObjLambda(ObjLambda&&)                 = delete;
            ObjLambda& operator=(ObjLambda&&)      = delete;


    };



    using global_function_type = Value(*)(ObjFunction*, func_args); // this pointer and func_args


    class DataSegment;

    class DataSegment {
        public:
        struct GlobalFunctions {
            std::vector<SharedPtr> global_funcs;

            GlobalFunctions() {
                global_funcs = std::vector<SharedPtr>();
            }

            void push(ObjFunction* func) {
                global_funcs.push_back(SharedPtr(obj_cast<ObjBase*>(func)));
            }



        };

        // Global Text Data essentially, in other words
        struct GlobalStrings {
        };


        GlobalFunctions global_functions;


        void add_global_function(Context*, global_function_type);

        ObjFunction* get_global_function(size_t inx) {
            return obj_cast<ObjFunction*>(global_functions.global_funcs.at(inx).get_ptr());
        }

        void add_global_string() {
        }

    };

    class MemberFunctions;

    class MemberFunctions {
        public:
        using offset_table = hash_map<size_t, bind_function_type>;


        offset_table string_members;
        offset_table array_members;
        offset_table hash_table_members;

        MemberFunctions() {
            string_members = offset_table();
            array_members = offset_table();
            hash_table_members = offset_table();
        }

    };

    template<class K, class V>
    using offset_hash_map = hash_map<K, V>;

    // SYMBOL LOOKUP TABLE IN ORDER TO REPLACE THE READ-ONLY STRINGS DATA SEGMENT
    // USING THIS METHOD, WE CAN USE INCREMENTAL REFERENCE COUNTING FOR ALL THE CONST_IDS AND MEMBER ATTRIBUTES AND CONSTANT LOOKUP WITHOUT CALCULTING ANY HASH VALUES
    // THE LOGIC IS AS FOLLOWS AT COMPILE TIME - WHETHER THAT IS THE BYTE COMPILER OR DURING THE PARSING, OR ANY OTHER CODE OPTIMIZATION PROCESS
    // if(is_offset_symbol_defined("a")) { } // do nothing
    // else context->offset_table["a"] = context->hash_incremental++; // insert_symbol_offset("a")
    // This "incremental" approach ensures perfect uniqueness without having to use perfect hash function or similar
    // WE ARE ALSO AIMING TO ENSURE THE (NEAR) CONSTANT IN-MEMORY LOOKUP OF VARIABLES AND MEMBER ATTRIBUTES AT RUNTIME - Check out the /Material/skarupke-benchmark for the benchmarks
    // This doesn't cause ANY conflicts because IDs and members, even though are of the same hash reference, have different lookup points in memory:
    // - Ids: the hash table of a scope (variable lookup)
    // - Members: the hash table within an object instance or the attached context
    using offset_symbol_lookup_table = offset_hash_map<std::string, size_t>;
    using offset_symbol_to_str_lookup_table = offset_hash_map<size_t, std::string>;
    // using offset_symbol_lookup_table = std::unordered_map<std::string, size_t>;

    template<class _CustomMemoryManagement = CustomMemoryManagement>
    class _Context : public _CustomMemoryManagement // Achieving Empty Base Optimization (EBO)
    {
        public:

        bool initialized { false };
        bool built_ins_set { false };

        struct BuiltIns {
            using scope_table = hash_map<size_t, Value>;
            // Lightweight built-in functions 
            // Built-in(TOP-LEVEL/GLOBAL) FUNCTIONS: This is needed as the ObjFunction is referenced by pointer through Value so there is no ownership so we need to make sure all the funcs are still alive (lifecycle is still kept) in the running program without resulting in UB
            hash_map<std::string, SharedPtr> funcs; 
            scope_table scope;

            BuiltIns() {

            }

            void add_func(const std::string& func_name, const SharedPtr& func) {
                funcs[func_name] = func;
            }

            SharedPtr get_func(const std::string& func_name) {
                // TODO: SAFETY CHECK
                return funcs[func_name];
            }

            void add_sym(size_t sym, const Value& value) {
                scope[sym] = value;
            }

            Value get_sym(size_t sym) {
                scope_table::iterator entry = scope.find(sym);

                if(entry != scope.end()) {
                    // COPY CONSTRUCTOR INVOKED HERE OK
                    return entry->second;
                }

                return Null();
            }

        };


        BuiltIns builtins;


        DataSegment data_segment;
        MemberFunctions member_functions;
        offset_symbol_lookup_table offset_table;
        offset_symbol_to_str_lookup_table offset_key_table;
        size_t hash_incremental {1}; // USE 0 AS THE NON-EXISTENT ITEM FOR THE OFFSET TABLE

        _Context() {
            offset_table = offset_symbol_lookup_table(); // NOT NEEDED BUT SOME HASH TABLE IMPLEMENTATIONS MIGHT REQUIRE IT IF THE CONSTRUCTOR IS EXPLICIT?
            // offset_table.reserve(10);
            // offset_table.reserve(10) RESOLVES the following when compiling with -static: "Conditional jump or move depends on uninitialised value(s)"
            //==17643==    by 0x41755A: DeclAPI::_Context<DeclAPI::CustomMemoryManagement>::insert_if_not_and_get_symbol_offset(std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> > const&) (in /home/alex/Project/DeclLang/out.out)
            // ==17643==    by 0x4062BC: DeclAPI::setUpContext(DeclAPI::_Context<DeclAPI::CustomMemoryManagement>*) (in /home/alex/Project/DeclLang/out.out)
            // ==17643==    by 0x4080E2: main (in /home/alex/Project/DeclLang/out.out)

        }

        /*
        bool is_offset_symbol_defined(const std::string& sym) {
            offset_symbol_lookup_table::iterator entry = offset_table.find(sym);

            return entry != offset_table.end();
        }

        size_t insert_symbol_offset(const std::string& sym) {
            // NOTE: USED IN COMBINATION WITH is_offset_symbol_defined
            // ONLY IF is_offset_symbol_defined(sym) evaluates to false
            if(!is_offset_symbol_defined(sym)) {
                return (offset_table[sym] = hash_incremental++);
            }
            return 0; // NOT INSERTED
        }

        size_t get_symbol_offset(const std::string& sym) {
            offset_symbol_lookup_table::iterator entry = offset_table.find(sym);

            if(entry != offset_table.end()) {
                return entry->second;
            }

            return 0; // NOT-EXISTENT ITEM
        }
        */

        size_t insert_if_not_and_get_symbol_offset(const std::string& sym) {
            offset_symbol_lookup_table::iterator entry = offset_table.find(sym);

            // INSERT IF NOT PRESENT
            if(entry == offset_table.end()) {
                offset_key_table[hash_incremental] = sym;
                return (offset_table[sym] = hash_incremental++);
            }

            return entry->second;

        }

        // TODO: Perhaps, refactor to class Context: public ObjBase, public DataSegment?
        void add_global_function(Context* context, global_function_type func_ptr) {
            data_segment.add_global_function(context, func_ptr);
        }

        ObjFunction* get_global_function(size_t inx) {
            return data_segment.get_global_function(inx);
        }


        inline ObjArray* makeObjArray();
        inline SharedPtr makeSharedArray();
        inline Array makeArray();
        inline Array makeArray(std::initializer_list<Value>);

        inline ObjHashTable* makeObjHashTable();
        inline SharedPtr makeSharedHashTable();
        inline HashTable makeHashTable();

        // inline String makeString(const String&);
        inline ObjString* makeObjString(String&&);
        inline SharedPtr makeSharedString(String&&);
        inline StringWrapper makeString(String&&);


        ObjFunction* makeObjFunction(global_function_type);
        SharedPtr makeSharedFunction(global_function_type);


        ObjNamespace* makeObjNamespace();
        SharedPtr makeSharedNamespace();
        Namespace makeNamespace();

        inline ObjLambda* makeObjLambda(ByteCodeGenerator::ByteCodeSection*);
        inline SharedPtr makeSharedLambda(ByteCodeGenerator::ByteCodeSection*);
        inline Lambda makeLambda(ByteCodeGenerator::ByteCodeSection*);
    };


    // TODO: template<class T> _Context<T> ?

    // START: NAMESPACE DEF


    template<>
    ObjNamespace* Context::makeObjNamespace() {
        Context* current_context = this;

        ObjNamespace* obj_namespace = 
                                this->custom_new<ObjNamespace>();

        obj_namespace->attach_context(current_context);

        // assert(obj_str->ref_count() == 0);


        return obj_namespace;
    }

    template<>
    SharedPtr Context::makeSharedNamespace() {
        return SharedPtr(
            this->makeObjNamespace()
        );
    }

    template<>
    Namespace Context::makeNamespace() {
        return Namespace(
            this->makeSharedNamespace()
        );
    }
    // END: NAMESPACE DEF


    // START: STRING DEF

    template<>
    inline ObjString* Context::makeObjString(String&& str) {
        Context* current_context = this;

        ObjString* obj_str = this->custom_new<ObjString>(std::move(str));


        obj_str->attach_context(current_context);

        // assert(obj_str->ref_count() == 0);


        return obj_str;
    }

    template<>
    inline SharedPtr Context::makeSharedString(String&& str) {
        return SharedPtr(
            makeObjString(std::move(str))
        );
    }

    template<>
    inline StringWrapper Context::makeString(String&& str) {
        return StringWrapper(
            makeSharedString(std::move(str))
        );
    }

    // END: STRING DEF

    template<class T>
    using UniquePtr = std::unique_ptr<T>;

    Context* makeContext();
    UniquePtr<Context> makeUniqueContext();

    Context* makeContext() {

        Context* ctxptr = new Context();

        return ctxptr;
    }

    UniquePtr<Context> makeUniqueContext() {
        return UniquePtr<Context>(makeContext());
    }



    // Basic Global Function
    // NOTE: It is optimal that all objects inherit ObjBase as it is much more flexible to wrap them into Value whether as a direct pointer or SharedPtr
    class ObjFunction : public ObjBase {

        protected:
            global_function_type func_ptr { nullptr };

        public:

        // Context* context { nullptr };

        ObjFunction(global_function_type func_ptr) : ObjBase(), func_ptr{func_ptr} {

        }


        // COPY HERE IS NATURAL - It is a primitive (trivial type)
        global_function_type get_func_ptr() {
            return func_ptr;
        }

        ObjFunction(const ObjFunction&)            = delete;
        ObjFunction& operator=(const ObjFunction&) = delete;
        ObjFunction(ObjFunction&&)                 = delete;
        ObjFunction& operator=(ObjFunction&&)      = delete;

        // Invoker, essentially in other words
        // NOTE: always_inline is needed and safe to use here since the function is a one-liner essentially and plus it inlines for -O0 optimizations
        Value call(func_args args) __attribute__((always_inline)) {
            // NOTE: Move and Copy semantics are redundant for initializer_list. Referencing it means no move or copy involved whatsoever. It simply passes on the read-only pointer.
            // For more, refer to https://en.cppreference.com/w/cpp/utility/initializer_list.html
            return func_ptr(this, args);
        }


    };


    
    template<>
    ObjFunction* Context::makeObjFunction(global_function_type func_ptr) {

        Context* current_context = this;

        ObjFunction* func = this->custom_new<ObjFunction>(func_ptr);


        func->attach_context(current_context);

        return func;

    }

    template<>
    SharedPtr Context::makeSharedFunction(global_function_type func_ptr) {
        return SharedPtr(
            this->makeObjFunction(func_ptr)
        );
    }


    void DataSegment::add_global_function(Context* context, global_function_type func_ptr) {

        global_functions.push(
            context->makeObjFunction(func_ptr)
        );

    }

    Boolean makeBoolean(bool _bool) {
        return Boolean(_bool);
    }

    Number makeNumber(num_type n) {
        return Number(n);
    }


    Null makeNull() {
        return Null();
    }

    /*
    // ObjArray* arrptr = new ObjArray();
    // This line produces the following for whatever reason
In constructor ‘DeclAPI::SharedPtr::SharedPtr(DeclAPI::SharedPtr&&)’,
    inlined from ‘DeclAPI::FunctionBind::FunctionBind(DeclAPI::FunctionBind&&)’ at ./decl/lib/DeclAPI.hpp:532:13,
    inlined from ‘DeclAPI::Value& DeclAPI::Value::operator=(DeclAPI::Value&&)’ at ./decl/lib/DeclAPI.hpp:1894:17,
    inlined from ‘std::_Require<std::__not_<std::__is_tuple_like<_Tp> >, std::is_move_constructible<_Tp>, std::is_move_assignable<_Tp> > std::swap(_Tp&, _Tp&) [with _Tp = DeclAPI::Value]’ at /usr/include/c++/13/bits/move.h:199:11:
./decl/lib/DeclAPI.hpp:192:40: error: ‘__tmp.DeclAPI::Value::<unnamed>.DeclAPI::Value::._anon_97::obj.DeclAPI::SharedPtr::ptr’ may be used uninitialized [-Werror=maybe-uninitialized]
  192 |         SharedPtr(SharedPtr&& other) : ptr{other.ptr} {
      |                                        ^~~~~~~~~~~~~~
In file included from /usr/include/c++/13/bits/exception_ptr.h:41,
                 from /usr/include/c++/13/exception:164,
                 from /usr/include/c++/13/ios:41,
                 from /usr/include/c++/13/ostream:40,
                 from /usr/include/c++/13/iostream:41,
                 from tests/api/main.cpp:1:
/usr/include/c++/13/bits/move.h: In function ‘std::_Require<std::__not_<std::__is_tuple_like<_Tp> >, std::is_move_constructible<_Tp>, std::is_move_assignable<_Tp> > std::swap(_Tp&, _Tp&) [with _Tp = DeclAPI::Value]’:
/usr/include/c++/13/bits/move.h:197:11: note: ‘__tmp.DeclAPI::Value::<unnamed>.DeclAPI::Value::._anon_97::obj.DeclAPI::SharedPtr::ptr’ was declared here
  197 |       _Tp __tmp = _GLIBCXX_MOVE(__a);
      |           ^~~~~
cc1plus: all warnings being treated as errors
make: *** [Makefile:22: run_api_tests] Error 1
    */

    template<>
    inline ObjArray* Context::makeObjArray() {

        Context* current_context = this;


        ObjArray* arrptr = this->custom_new<ObjArray>();

        arrptr->attach_context(current_context);


        return arrptr;
    }


    template<>
    inline SharedPtr Context::makeSharedArray() {
        return SharedPtr(this->makeObjArray());
    }

    template<>
    inline Array Context::makeArray() {
        return Array(this->makeSharedArray());
    }

    template<>
    inline Array Context::makeArray(std::initializer_list<Value> args) {
        SharedPtr arr = this->makeSharedArray();

        ObjArray* arr_ptr = obj_cast<ObjArray*>(arr.get_ptr());

        for(auto start = args.begin(); start != args.end(); start++) {
            arr_ptr->push(
                *start
            );
        }

        return Array(arr);
    }

    template<>
    inline ObjHashTable* Context::makeObjHashTable() {

        Context* current_context = this;


        ObjHashTable* hash_table_ptr = this->custom_new<ObjHashTable>();

        hash_table_ptr->attach_context(current_context);


        return hash_table_ptr;
    }


    template<>
    inline SharedPtr Context::makeSharedHashTable() {
        return SharedPtr(this->makeObjHashTable());
    }

    template<>
    inline HashTable Context::makeHashTable() {
        return HashTable(this->makeSharedHashTable());
    }

    template<>
    inline ObjLambda* Context::makeObjLambda(ByteCodeGenerator::ByteCodeSection* lambda_section) {

        Context* current_context = this;


        ObjLambda* lambda_ptr = this->custom_new<ObjLambda>(lambda_section);

        lambda_ptr->attach_context(current_context);


        return lambda_ptr;
    }


    template<>
    inline SharedPtr Context::makeSharedLambda(ByteCodeGenerator::ByteCodeSection* lambda_section) {
        return SharedPtr(this->makeObjLambda(lambda_section));
    }

    template<>
    inline Lambda Context::makeLambda(ByteCodeGenerator::ByteCodeSection* lambda_section) {
        return Lambda(this->makeSharedLambda(lambda_section));
    }

    #define function_always_inline __attribute__((always_inline))

    // START: DECL OPERATIONS

    inline Value callFunc(const char*, ObjFunction*, func_args) function_always_inline;
    inline Value callFunc(const char*, const FunctionBind&, func_args) function_always_inline;
    inline Value callFunc(const char*, const Value&, func_args) function_always_inline;

    inline Value plus(const char*, const Value&, const Value&);
    inline Value storeMember(const char*, const Value&, size_t, const Value&) function_always_inline;
    inline Value getMember(const char*, const Value&, size_t) function_always_inline;

    // END: DECL OPERATIONS

    // inline FunctionBind getMember(const char*, const Value&, size_t); // NOTE: OPTIMIZATION: PROBABLY FOR THE S2S COMPILER LEVEL GENERATION
    // inline FunctionBind getMember(const char*, const Value&, const char*); // NOTE: DEPRICATED

  
    /*
    // NOTE: DEPRICATED DUE TO THE Context::Offset_Table
    inline FunctionBind getMember(const char* message, const Value& value, const char* member_const_char) {
        return getMember(message, value, cacl_member_offset(member_const_char));
    }
    */
  inline Value valueAsBoolean(const Value& value) {
    ValueType t = value.type;

    switch(t) {
        case ValueType::Number: {
            return makeBoolean(value.num.n >= 1);
        }
        case ValueType::Boolean: {
            return value;
        }
        case ValueType::Array: {
            // TODO: arr.size() != 0
            return makeBoolean(true);
        }
        case ValueType::String: {
            ObjString* str =  obj_cast<ObjString*>(value.obj.get_ptr());

            return makeBoolean(str->size() != 0);
        }
        case ValueType::Namespace: {
            return makeBoolean(true);
        }
        case ValueType::ByteCodeSectionFunc: 
        case ValueType::Lambda:
        {
            return makeBoolean(true);
        }
        default: {
            break;
        }
    }

    return makeBoolean(false);
  }

    // NOTE: Function Pointers for the built-in namespace references such sys.stdout, sys.getcwd, etc.
    namespace NamespaceFunctions {

        /*
        // NOT USING FUNCTION_BIND DUE TO THE SELF-REFENCING NAMESPACE BUG IF THE NAMESPACE IS THE ONE BOUND
        Value zoo(const char* message, ObjBase* obj_base, func_args args) {
            Value item = DECL_ARGS_GET(args, 0);

            return item;
        }
        */

        Value zoo(ObjFunction* _this, func_args args) {
            Value a = DECL_ARGS_GET(args, 0);

            return a;
        }


        Value sys_stdout(ObjFunction* _this, func_args args) {
            for(size_t i = 0; i < args.size(); i++) {
                const Value& item = DECL_ARGS_GET(args, i);
                printValue(std::cout, item);
                if(i < args.size() - 1) {
                    std::cout << ' ';
                }
            }
            std::cout << '\n';

            // TODO: Decide if we want to return 0 in this case ...
            return makeNumber(0);
            // return Null();
        }

        Value decl_assert(ObjFunction* _this, func_args args) {
            assert(args.size() == 1); // TODO: Throw an exception

            const Value& item = DECL_ARGS_GET(args, 0);

            if(!valueAsBoolean(item).boolean._bool) {
                throw AssertionError("Assertion Failed");
            }

            return makeBoolean(true);
        }

        Value create_namespace(ObjFunction* _this, func_args args) {
            if(args.size() != 0) {
                // TODO: Throw?
            }
            return _this->context->makeNamespace();
        }

        Value create_array(ObjFunction* _this, func_args args) {
            Value arr = _this->context->makeArray();

            ObjArray* arr_ptr = obj_cast<ObjArray*>(arr.obj.get_ptr());

            for(size_t i = 0; i < args.size(); i++) {
                const Value& item = DECL_ARGS_GET(args, i);
                arr_ptr->push(item);
            }

            return arr;
        }

        Value create_hash_table(ObjFunction* _this, func_args args) {
            if(args.size() != 0) {
                throw RuntimeException("This function cannot accept more than 1 argument.");
            }

            Value hash_table = _this->context->makeHashTable();

            return hash_table;
        }

        Value function_that_throws(ObjFunction* _this, func_args args) {

            if(args.size() > 1) {
                throw RuntimeException("This function cannot accept more than 1 argument.");
            }

            return makeNumber(0);
        }

        Value get_clock(ObjFunction* _this, func_args args) {
            if(args.size() != 0) {
                // TODO: Throw?
            }
            return makeNumber(
                static_cast<double>(clock()) // (double)CLOCKS_PER_SEC
            );

        }

        Value get_now(ObjFunction* _this, func_args args) {
            if(args.size() != 0) {
                // TODO: Throw?
            }
            using namespace std::chrono;

            return makeNumber(
                duration_cast<milliseconds>(
                    system_clock::now().time_since_epoch()
                ).count() / static_cast<long double>(1000)
            );
        }

        Value to_str(ObjFunction* _this, func_args args) {
            if(args.size() != 1) {
                throw RuntimeException("to_str only takes one argument");
            }
            const Value& value = DECL_ARGS_GET(args, 0);

            return _this->context->makeString(String(
                ValueToStdString(value)
            ));
        }

    }

    namespace MemberFunctionPointers {


        Value array_push(const char* message, ObjBase* obj_base, func_args args) {
            if(args.size() != 1) {
                throw RuntimeException("The push function at least takes 1 argument.");
            }

            const Value& item = DECL_ARGS_GET(args, 0);

            ObjArray* arr = obj_cast<ObjArray*>(obj_base);

            return arr->push(item);

        }

        Value array_pop(const char* message, ObjBase* obj_base, func_args args) {
            if(args.size() != 0) {
                // TODO: THROW message
                assert(1);
            }

            ObjArray* arr = obj_cast<ObjArray*>(obj_base);

            if(arr->size() == 0) {
                throw RuntimeException("Nothing to pop!");
            }


            return arr->pop();
        }

        Value array_size(const char* message, ObjBase* obj_base, func_args args) {
            ObjArray* arr = obj_cast<ObjArray*>(obj_base);

            // TODO: SIZE_T TYPE FOR THE VALUE CLASS
            return makeNumber(arr->size());
        }

        Value hash_table_entries(const char* message, ObjBase* obj_base, func_args args) {
            if(args.size() != 0) {
                // TODO: THROW message
                assert(args.size() == 1);
            }


            Value entries = obj_base->context->makeArray();
            ObjArray* raw_entries = obj_cast<ObjArray*>(entries.obj.get_ptr());
            ObjHashTable* obj_hash_table = obj_cast<ObjHashTable*>(obj_base);

            for(auto start = obj_hash_table->begin(); start != obj_hash_table->end(); start++) {
                Value entry = obj_base->context->makeArray();
                ObjArray* raw_entry = obj_cast<ObjArray*>(entry.obj.get_ptr());

                raw_entry->push(
                    start->first
                );
                raw_entry->push(
                    start->second
                );

                raw_entries->push(entry);

            }


            return entries;
        }

        // DEPRICATED: Making strings OPERATIONS immutable for Decl Design Reasons
        // TODO: NEVER USE THIS FUNCTION AND REMOVE IT FROM THE API TESTS
        Value string_append(const char* message, ObjBase* obj_base, func_args args) {
            if(args.size() != 1) {
                // TODO: THROW message
                assert(args.size() == 1);
            }
            const Value& item = DECL_ARGS_GET(args, 0);

            assert(item.type == ValueType::String);

            ObjString* str = obj_cast<ObjString*>(obj_base);


            str->append(item._cast_string_ptr()->base_string());

            // std::cout << "string_append HIT: " << str->base_string() << std::endl;

            return makeNull();

        }

        Value string_upper(const char* message, ObjBase* obj_base, func_args args) {
            if(args.size() != 0) {
                // TODO: THROW message
                assert(1);
            }

            ObjString* str = obj_cast<ObjString*>(obj_base);


            const DeclString& _str = str->base_string();

            String upper_str;

            upper_str.reserve(_str.length());

            for (char c : _str) {
                upper_str += static_cast<char>(
                    std::toupper(static_cast<unsigned char>(c))
                );
            }

            return str->context->makeString(String(
                std::move(upper_str)
            ));
        }

        Value string_is_digit(const char* message, ObjBase* obj_base, func_args args) {
            if(args.size() != 0) {
                // TODO: THROW message
                assert(1);
            }

            ObjString* str = obj_cast<ObjString*>(obj_base);


            const DeclString& _str = str->base_string();

            for(char c : _str) {
                if(!(c >= '0' && c <= '9')) {
                    return makeBoolean(false);
                }

            }

            return makeBoolean(true);

        }

        Value string_length(const char* message, ObjBase* obj_base, func_args args) {
            if(args.size() != 0) {
                // TODO: THROW message
                assert(1);
            }

            ObjString* str = obj_cast<ObjString*>(obj_base);

            const DeclString& _str = str->base_string();

            return makeNumber(_str.length());
        }
    } // MemberFunctionPointers


    /*
    namespace MemberSymbols {
        const char* _push = "push";
        const char* _append = "append";

    } // MemberSymbols
    */

    #define cacl_member_offset(member_symbol) reinterpret_cast<size_t>(member_symbol) 

    // NOTE: Initialize the Decl Environment
    void setUpContext(Context* context) {

        #define ASSIGN_ARRAY_MEMBER(member_symbol, value) context->member_functions.array_members[cacl_member_offset(member_symbol)] = value
        #define ASSIGN_STRING_MEMBER(member_symbol, value) context->member_functions.string_members[cacl_member_offset(member_symbol)] = value
        #define ASSIGN_HASH_TABLE_MEMBER(member_symbol, value) context->member_functions.hash_table_members[cacl_member_offset(member_symbol)] = value


        // ADDING THE BUILT-IN SYMBOLS. The hash_incremental just keeps incrementing for the new symbols at compile time.
        size_t push_sym_offset = context->insert_if_not_and_get_symbol_offset("push"); 
        size_t append_sym_offset = context->insert_if_not_and_get_symbol_offset("append");

        size_t upper_sym_offset = context->insert_if_not_and_get_symbol_offset("upper"); 
        size_t length_sym_offset = context->insert_if_not_and_get_symbol_offset("length");


        assertm(
            "ENSURE BUILT-IN SYMBOLS ARE CORRECTLY DEFINED AND INSERTED",
            push_sym_offset != 0 &&
            append_sym_offset != 0
        );

        ASSIGN_ARRAY_MEMBER(
            push_sym_offset,
            MemberFunctionPointers::array_push
        );

        ASSIGN_ARRAY_MEMBER(
            context->insert_if_not_and_get_symbol_offset("pop"),
            MemberFunctionPointers::array_pop
        );

        ASSIGN_ARRAY_MEMBER(
            context->insert_if_not_and_get_symbol_offset("size"),
            MemberFunctionPointers::array_size
        );

        ASSIGN_STRING_MEMBER(
            append_sym_offset,
            MemberFunctionPointers::string_append
        );

        ASSIGN_STRING_MEMBER(
            upper_sym_offset,
            MemberFunctionPointers::string_upper
        );

        ASSIGN_STRING_MEMBER(
            length_sym_offset,
            MemberFunctionPointers::string_length
        );

        ASSIGN_STRING_MEMBER(
            context->insert_if_not_and_get_symbol_offset("isdigit"),
            MemberFunctionPointers::string_is_digit
        );

        ASSIGN_HASH_TABLE_MEMBER(
            context->insert_if_not_and_get_symbol_offset("entries"),
            MemberFunctionPointers::hash_table_entries
        );

        context->initialized = true;


    }

    void setUpBuilts(Context* context) {

        Context::BuiltIns& builtins = context->builtins; // alias

        // START: FUNCTIONS
        builtins.add_func(
            "zoo_func",
            context->makeSharedFunction(NamespaceFunctions::zoo)
        );

        builtins.add_func(
            "stdout",
            context->makeSharedFunction(NamespaceFunctions::sys_stdout)
        );

        builtins.add_func(
            "assert",
            context->makeSharedFunction(NamespaceFunctions::decl_assert)
        );

        builtins.add_func(
            "get_clock",
            context->makeSharedFunction(NamespaceFunctions::get_clock)
        );

        builtins.add_func(
            "get_now",
            context->makeSharedFunction(NamespaceFunctions::get_now)
        );

        builtins.add_func(
            "namespace",
            context->makeSharedFunction(NamespaceFunctions::create_namespace)
        );

        builtins.add_func(
            "to_str",
            context->makeSharedFunction(NamespaceFunctions::to_str)
        );

        builtins.add_func(
            "function_that_throws",
            context->makeSharedFunction(NamespaceFunctions::function_that_throws)
        );

        builtins.add_func(
            "array",
            context->makeSharedFunction(NamespaceFunctions::create_array)
        );

        builtins.add_func(
            "hash_table",
            context->makeSharedFunction(NamespaceFunctions::create_hash_table)
        );
        // END: FUNCTIONS

        // START: Sys namespace
        Value sys = context->makeNamespace();

        Value zoo = context->makeNamespace(); // FOR TESTING NESTED NAMESPACE such as sys.zoo.zoo_func()


        // zoo.zoo_func = () => {}
        storeMember(
            "LINE 1886",
            zoo,
            context->insert_if_not_and_get_symbol_offset("zoo_func"),
            obj_cast<ObjFunction*>(
                builtins.get_func("zoo_func").get_ptr()
            )
        );

        // sys.zoo = zoo
        storeMember(
            "LINE 1886",
            sys,
            context->insert_if_not_and_get_symbol_offset("zoo"),
            zoo
        );

        // sys.stdout = () => {}
        storeMember(
            "LINE 1886",
            sys,
            context->insert_if_not_and_get_symbol_offset("stdout"),
            obj_cast<ObjFunction*>(
                builtins.get_func("stdout").get_ptr()
            )
        );


        // sys.get_clock = () => {}
        storeMember(
            "LINE 1864",
            sys,
            context->insert_if_not_and_get_symbol_offset("get_clock"),
            obj_cast<ObjFunction*>(
                builtins.get_func("get_clock").get_ptr()
            )
        );

        // sys.get_now = () => {}
        storeMember(
            "LINE 1864",
            sys,
            context->insert_if_not_and_get_symbol_offset("get_now"),
            obj_cast<ObjFunction*>(
                builtins.get_func("get_now").get_ptr()
            )
        );


        // END: Sys namespace


        // START: ADDING SYMBOLS FOR THE BUILT-IN TOP-LEVEL(GLOBAL) SCOPE

        builtins.add_sym(
            context->insert_if_not_and_get_symbol_offset("sys"),
            sys
        );

        
        builtins.add_sym(
            context->insert_if_not_and_get_symbol_offset("function_that_throws"),
            obj_cast<ObjFunction*>(
                builtins.get_func("function_that_throws").get_ptr()
            )
        );

        builtins.add_sym(
            context->insert_if_not_and_get_symbol_offset("print"),
            obj_cast<ObjFunction*>(
                builtins.get_func("stdout").get_ptr()
            )
        );

        builtins.add_sym(
            context->insert_if_not_and_get_symbol_offset("assert"),
            obj_cast<ObjFunction*>(
                builtins.get_func("assert").get_ptr()
            )
        );

        builtins.add_sym(
            context->insert_if_not_and_get_symbol_offset("namespace"),
            obj_cast<ObjFunction*>(
                builtins.get_func("namespace").get_ptr()
            )
        );

        builtins.add_sym(
            context->insert_if_not_and_get_symbol_offset("array"),
            obj_cast<ObjFunction*>(
                builtins.get_func("array").get_ptr()
            )
        );

        builtins.add_sym(
            context->insert_if_not_and_get_symbol_offset("hash_table"),
            obj_cast<ObjFunction*>(
                builtins.get_func("hash_table").get_ptr()
            )
        );

        builtins.add_sym(
            context->insert_if_not_and_get_symbol_offset("to_str"),
            obj_cast<ObjFunction*>(
                builtins.get_func("to_str").get_ptr()
            )
        );

        // END: ADDING SYMBOLS FOR THE BUILT-IN TOP-LEVEL(GLOBAL) SCOPE


        context->built_ins_set = true;
    }

    // MUST BE SET UP AFTER setUpBuilts due to the sys namespace having to be defined
    void setUpSysArguments(Context* context, int argc, char** argv) {
        Context::BuiltIns& builtins = context->builtins; // alias

        Value sys = builtins.get_sym(
            context->insert_if_not_and_get_symbol_offset("sys")
        );

        Value sys_args = context->makeArray();

        ObjArray* arr = obj_cast<ObjArray*>(sys_args.obj.get_ptr());

        for(int i = 1; i < argc; i++) {

            arr->push(
                context->makeString(
                    String(
                        argv[i]
                    )
                )
            );

        }

        storeMember(
            "LINE 1735",
            sys,
            context->insert_if_not_and_get_symbol_offset("argv"),
            sys_args
        );


    }





} // namespace DeclAPI


// DEFINITIONS OF the DeclAPI namespace
// Value/SharedPtr Constructors and Assignments
namespace DeclAPI {

    inline void SharedPtr::release_ref()
    {
        if(ptr == nullptr) {
            return;
        }


        /*
        #ifdef DECL_CYCLE_COLLECT
        // During the C++ RAII with "delete obj", this prevents Invalid Memory Access on the Dangling (freed) memory/pointer during the cycle clean-up of circular references
        // Skipping the look-up is necessary since it is not needed (during the execution of the normal program) outside of the Garbage Cycle Collector (for now).
        // In other words, we can safely rely on the reference counting during the normal execution of the program (with no circular references).
        // start_clean_up is turned on for the clean up of the circular references :)
        if(start_clean_up && CustomMemoryManagement::is_marked(ptr)) {
            return;
        }

        #endif
        */

        // std::cout << "ptr->ref_count(): " << ptr->ref_count() << std::endl;

        /*
        if (ptr->ref_count() == 0) // Pointer is already dangling at this point
        {
            return;
        }
        */

        ptr->dec_ref();


        if (ptr->ref_count() == 0)
        {
            ObjBase* derived = ptr; // obj_cast<T*>(ptr);

            // alloc.destroy(derived); // derived->~T();

            // size_t __n is Unused unless __cpp_sized_deallocation is defined.
            // See: https://github.com/gcc-mirror/gcc/blob/master/libstdc%2B%2B-v3/include/bits/new_allocator.h#L156
            // Simplified: https://gcc.gnu.org/onlinedocs/gcc-4.6.3/libstdc++/api/a00958_source.html
            // alloc.deallocate(derived, 1); // ::operator delete(derived);

            this->ptr->context->custom_delete(derived);
        }

        // Moved to release_ref_and_nullify for micro optimization
        // ptr = nullptr;

    }


    inline Value::Value(Boolean&& _boolean) {
        new(&boolean) Boolean(std::move(_boolean));
        type = ValueType::Boolean;
    }

    inline Value::Value(Number&& number) {
        // operator= for primitive values is ALSO OK for unions. However, since this is actually a Wrapper class - we are totally OK.
        // num = number;
        new(&num) Number(std::move(number));
        type = ValueType::Number;
    }

    inline Value::Value(Null&&) {
        type = ValueType::Null;
    }

    inline Value::Value(Array&& array) {
        new(&obj) SharedPtr(std::move(array.obj));
        type = ValueType::Array;
    }

    inline Value::Value(HashTable&& hash_table) {
        new(&obj) SharedPtr(std::move(hash_table.obj));
        type = ValueType::HashTable;
    }

    inline Value::Value(StringWrapper&& str_wrapper) {
        new(&obj) SharedPtr(
            std::move(str_wrapper.obj)
            // new ObjString(std::move(str))
        );

        type = ValueType::String;

    }

    inline Value::Value(Namespace&& _namespace) {
        new(&obj) SharedPtr(
            std::move(_namespace.obj)
        );
        type = ValueType::Namespace;
    }

    inline Value::Value(FunctionBind&& function_bind) {
        new(&this->function_bind) FunctionBind(
            std::move(function_bind)
        );
        // this->function_bind.obj = SharedPtr(nullptr);
        // this->function_bind.function_bind_p = nullptr;

        type = ValueType::FunctionBind;
        // function_bind.function_bind_p = nullptr;
    }

    inline Value::Value(ObjFunction* function) {
        // Assignment OK with Primitives if within a union
        this->func = function;
        type = ValueType::Function;
    }

    inline Value::Value(Lambda&& _lambda) {
        new(&obj) SharedPtr(
            std::move(_lambda.obj)
        );
        type = ValueType::Lambda;
    }

     inline Value::Value(ByteCodeGenerator::ByteCodeSection* func_bytecode_section) {
        type = ValueType::ByteCodeSectionFunc;

        // Assignment OK with Primitives if within a union
        this->func_section = func_bytecode_section;
     }


    inline Value::Value(const Value& lvalue) {
        type = lvalue.type;
        switch (type)
        {
            case ValueType::Boolean: {
                /*
                std::cout << "START: AAAAA" << std::endl;
                std::cout << (this->boolean._bool) << std::endl;
                std::cout << &this->boolean << std::endl;
                std::cout << "END: AAAAA" << std::endl;
                // boolean = Boolean(false);
                */
                new(&boolean) Boolean(lvalue.boolean);
                break;
            }
            case ValueType::Number:
            {
                new(&num) Number(lvalue.num);
                break;
            }
            case ValueType::String: {
                ObjString* l_str_obj = lvalue._cast_string_ptr();
                ObjString* str_obj = l_str_obj->context->custom_new<ObjString>(
                    l_str_obj->base_string()
                );
                // NOTE: RE-ATTACH THE CONTEXT SINCE WE NEED TO CREATE A NEW STRING OBJECT
                str_obj->attach_context(l_str_obj->context);
                new(&obj) SharedPtr(
                    str_obj
                );
                break;
            }
            case ValueType::Array:
            case ValueType::HashTable:
            case ValueType::Namespace:
            case ValueType::Lambda:
            {
               new(&obj) SharedPtr(lvalue.obj);
               break;
            }
            case ValueType::FunctionBind: {
                new(&function_bind) FunctionBind(
                    lvalue.function_bind
                );
                break;
            }
            case ValueType::Function: {
                // Assignment OK with Primitives if within a union
                this->func = lvalue.func;
                break;
            }
            case ValueType::ByteCodeSectionFunc: {
                this->func_section = lvalue.func_section;
                break;
            }
            default:
            {
                break;
            }
        }

    }

    inline Value::Value(Value&& rvalue) noexcept {
        type = rvalue.type;
        switch (type)
        {
            case ValueType::Boolean: {
                new(&boolean) Boolean(std::move(rvalue.boolean));
                break;
            }
            case ValueType::Number:
            {
                new(&num) Number(std::move(rvalue.num));
                break;
            }
            case ValueType::Array:
            case ValueType::HashTable:
            case ValueType::String:
            case ValueType::Namespace:
            case ValueType::Lambda:
            {
                new(&obj) SharedPtr(std::move(rvalue.obj));
                break;
            }
            case ValueType::FunctionBind: {
                // assert(rvalue.type == ValueType::FunctionBind);

                // new(&rvalue.function_bind) FunctionBind(); // THIS LINE COMPLETELY FIXES THE SKARUPKE "MAY BE UNITIALIZED" WARNING. Good clue as far as how to potentially debug this

                new(&function_bind) FunctionBind(
                    std::move(rvalue.function_bind)
                );
                break;
            }
            case ValueType::Function: {
                // Assignment OK with Primitives if within a union
                this->func = rvalue.func;
                break;
            }
            case ValueType::ByteCodeSectionFunc: {
                this->func_section = rvalue.func_section;
                break;
            }
            /*
            case ValueType::Null: { // BETTER OFF WITH CONDITIONAL JMP BUT IF THIS IS ENABLED, IT IS CONDITIONAL JMP AND INDIRECT JMP
                break;
            }
            */
            default:
            {
                break;
            }
        }

        // NOTE: Nullify the moved Value&& value
        // Note that it is not necessary to swap the Value (union) member with nullptr, or similar. based on its ValueType since ~Value() simply ignores "ValueType::Null" so while the union member may be "hanging", it is never ACTUALLY USED afterwards
        rvalue.type = ValueType::Null;
    }

    inline Value& Value::operator=(const Value& lvalue) {

        if (this == &lvalue)
        {
            return *this;
        }

        destroy_value();

        type = lvalue.type;

        switch (type) {

            case ValueType::Boolean:
            {
                new(&boolean) Boolean(lvalue.boolean);
                break;
            }
            case ValueType::Number:
            {
                new(&num) Number(lvalue.num);
                break;
            }
            case ValueType::String: {
                ObjString* l_str_obj = lvalue._cast_string_ptr();
                ObjString* str_obj = l_str_obj->context->custom_new<ObjString>(
                    l_str_obj->base_string()
                );
                // NOTE: RE-ATTACH THE CONTEXT SINCE WE NEED TO CREATE A NEW STRING OBJECT
                str_obj->attach_context(l_str_obj->context);
                new(&obj) SharedPtr(
                    str_obj
                );

                break;
            }
            case ValueType::Array:
            case ValueType::HashTable:
            case ValueType::Namespace:
            case ValueType::Lambda:
            {
                new(&obj) SharedPtr(lvalue.obj);
                break;
            }
            case ValueType::FunctionBind: {
                new(&function_bind) FunctionBind(
                    lvalue.function_bind
                );
                break;
            }
            case ValueType::Function: {
                // Assignment OK with Primitives if within a union
                this->func = lvalue.func;
                break;
            }
            case ValueType::ByteCodeSectionFunc: {
                this->func_section = lvalue.func_section;
                break;
            }
            default:
            {
                break;
            }
        }

        return *this;
    }

    // NOTE: TODO MUST: In order to, in some cases, avoid the jump table overhead, implement operator=(SharedPtr&&) optimization, (and operator=(Array*) more or less but that won't work for Array* since our Array will be hanging as rvalue if NOT USED where it can live on)
    // NOTE: MIGHT NOT BE NEEDED AFTER ALL DUE TO "START: OPTIMIZATIONS". HOWEVER, TO MAKE THE INTERFACE C++ FRIENDLY, WE ALSO IMPLEMENT the Value move assignment.
    Value& Value::operator=(Value&& rvalue) noexcept {

        // NOTE: MIGHT NOT BE NEEDED FOR operator=(Value&&) SINCE DECL WON'T ALLOW, AT COMPILE TIME, RVALUE = RVALUE, ONLY LVALUE = RVALUE
        // NOTE: STOPPED BY THE COMPILER ANYWAY
        // tests/api/main.cpp:361:21: error: moving ‘arr’ of type ‘DeclAPI::SharedPtr’ to itself [-Werror=self-move]
        //  361 |                 arr = std::move(arr);
        if (this == &rvalue)
        {
            return *this;
        }

        destroy_value();

        type = rvalue.type;

        switch(type) {
            case ValueType::Boolean: {
                new(&boolean) Boolean(std::move(rvalue.boolean));
                break;
            }
            case ValueType::Number: {
                new(&num) Number(std::move(rvalue.num));
                break;
            }
            case ValueType::Array:
            case ValueType::HashTable:
            case ValueType::String:
            case ValueType::Namespace:
            case ValueType::Lambda:
            {
                new(&obj) SharedPtr(std::move(rvalue.obj));
                break;
            }
            case ValueType::FunctionBind: {
                // assert(rvalue.type == ValueType::FunctionBind);
                // function_bind = std::move(rvalue.function_bind);
                new(&function_bind) FunctionBind(
                    std::move(rvalue.function_bind)
                );
                break;
            }
            case ValueType::Function: {
                // Assignment OK with Primitives if within a union
                this->func = rvalue.func;
                break;
            }
            case ValueType::ByteCodeSectionFunc: {
                // Assignment OK with Primitives if within a union
                this->func_section = rvalue.func_section;
                break;
            }
            /*
            case ValueType::Null: {
                break;
            }
            */
            default: {
                break;
            }
        }

        // NOTE: Nullify the moved Value&& value
        // Note that it is not necessary to swap the Value (union) member with nullptr, or similar. based on its ValueType since ~Value() simply ignores "ValueType::Null" so while the union member may be "hanging", it is never ACTUALLY USED afterwards
        rvalue.type = ValueType::Null;

        return *this;
    }

            
    // START: OPTIMIZATIONS
    // NOTE: This can only be RVALUE since once you store a primitive into a Value, it is always of (class Value).

    Value& Value::operator=(Boolean&& _boolean) {
        destroy_value();

        type = ValueType::Boolean;

        new(&boolean) Boolean(std::move(_boolean));

        return *this;
    }

    Value& Value::operator=(Number&& number) {
        destroy_value();

        type = ValueType::Number;

        new(&num) Number(std::move(number));

        return *this;
    }

    Value& Value::operator=(Array&& array) {
        destroy_value();

        type = ValueType::Array;
        new(&obj) SharedPtr(std::move(array.obj));

        return *this;

    }
    // END: OPTIMIZATIONS


    // Hashable Types: Boolean, Number, String
    bool Value::operator==(const Value& value) const {

        if(this->type != value.type) {
            return false;
        }

        if(this->type == ValueType::Number) {
            return this->num.n == value.num.n;
        }

        if(this->type == ValueType::Boolean) {
            return this->get_boolean()._bool == value.get_boolean()._bool;
        }

        if(this->type == ValueType::String) {
            ObjString* str_a = obj_cast<ObjString*>(this->obj.get_ptr());
            ObjString* str_b = obj_cast<ObjString*>(value.obj.get_ptr());

            return str_a->base_string() == str_b->base_string();
        }

        if(this->type == value.type) {
            return true;
        }

        return false;

    }


    // CRITICAL FOR PUSHING VARIABLES ONTO THE STACK MACHINE VIA: LoadVar - In particular, this is about the strings creating another copy of themselves by default via Value(const Value&) 
    // So this is considered to be an optimization for the LoadVar OpCode
    Value copyAsReference(const Value& lvalue) {
        Value v_c; // Value Copied

        ValueType type = lvalue.type;
        switch (type)
        {
            case ValueType::Boolean: {
                /*
                std::cout << "START: AAAAA" << std::endl;
                std::cout << (this->boolean._bool) << std::endl;
                std::cout << &this->boolean << std::endl;
                std::cout << "END: AAAAA" << std::endl;
                // boolean = Boolean(false);
                */
                new(&v_c.boolean) Boolean(lvalue.boolean);
                break;
            }
            case ValueType::Number:
            {
                new(&v_c.num) Number(lvalue.num);
                break;
            }
            // Preserve their identity by increasing the reference count
            case ValueType::Array:
            case ValueType::HashTable:
            case ValueType::Namespace:
            case ValueType::String:
            case ValueType::Lambda:
            {
               new(&v_c.obj) SharedPtr(lvalue.obj);
               break;
            }
            case ValueType::FunctionBind: {
                new(&v_c.function_bind) FunctionBind(
                    lvalue.function_bind
                );
                break;
            }
            case ValueType::Function: {
                // Assignment OK with Primitives if within a union
                v_c.func = lvalue.func;
                break;
            }
            case ValueType::ByteCodeSectionFunc: {
                v_c.func_section =  lvalue.func_section;
                break;
            }
            default:
            {
                break;
            }
        }

        v_c.type = type;

        return v_c;
    }

}

// DEFINITIONS OF _cast_*
namespace DeclAPI {

    inline ObjArray* Value::_cast_array_ptr() const {
        return obj_cast<ObjArray*>(obj.get_ptr());
    }

    inline ObjString* Value::_cast_string_ptr() const {
        return obj_cast<ObjString*>(obj.get_ptr());
    }

    inline ObjNamespace* Value::_cast_namespace_ptr() const {
        return obj_cast<ObjNamespace*>(obj.get_ptr());
    }

}

// DEFINITIONS OF Built-in Operators of Decl
namespace DeclAPI {

  inline Value callFunc(const char* message, ObjFunction* func_obj, func_args args) {
        // TODO: HANDLE MESSAGE BY THROWING AN EXCEPTION and message

        assert(func_obj->get_func_ptr() != nullptr);

        return func_obj->call(args);
    }

    inline Value callFunc(const char* message, const FunctionBind& function_bind, func_args args) {
        // TODO: HANDLE MESSAGE BY THROWING AN EXCEPTION and message
        assert(function_bind.function_bind_p != nullptr);

        return function_bind.invoke(message, args);
    }

    inline Value callFunc(const char* message, const Value& value, func_args args) {
        ValueType t = value.type;

        switch(t) {
            case ValueType::FunctionBind: {
                return callFunc(message, value.function_bind, args);
            }
            case ValueType::Function: {
                return callFunc(message, value.func, args);
            }
            default: {
                break;
            }
        }

        // TODO: THROW: NOT A FUNCTION
        return Value(Null());

    }


    inline Value plus(const char* message, const Value& left, const Value& right) {


        /*
            switch(t) {
                ...
                case ValueType::Number: {
                    // THE SINGLE IF STATEMENT IS MORE EFFICIENT THAN THE SWITCH CASE IF WE DON'T NEED THE WHOLE SWITCH CASE. THIS IS BECAUSE THE SWITCH CASE IS "CONDITIONAL JMP + INDIRECT JMP" WHERE THE IF IS JUST A "CONDITIONAL JMP". PLUS, IT IS MUCH MORE EASIER TO MAINTAIN SINCE THERE IS NO NESTED SWITCH CASE.
                    // WE CAN DO THIS SINCE THE RIGHT VALUE IS REQUIRED TO BE OF THE TYPE OF THE LEFT VALUE IN DECL WHEN USING BUILT-IN OPERATORS SUCH AS PLUS, MINUS, MULTIPICATION, ETC. IN OTHER WORDS, WE CAN'T DO THE FOLLOWING IN DECL: 12 + "100".
                    // THIS IS SPECIFIED FOR THE PURPOSES OF CONSISTENCY OF THE LANGUAGE ITSELF AND PERFORMANCE.

                    if(right.type != ValueType::Number) {
                    }
                }
                default: {
                break;
                }
            }
        */

        ValueType t = left.type;



        switch(t) {
            case ValueType::Boolean: {
                break;
            }
            case ValueType::Null: {
                break;
            }
            case ValueType::Number: {
                if(right.type != ValueType::Number) {
                    throw RuntimeException(
                        message
                    );
                    // TODO: THROW
                }

                return left.num.plus(right.num);
            }
            case ValueType::String: {
                break;
            }
            case ValueType::Array: {
                break;
            }
            case ValueType::HashTable: {
                break;
            }
            default: {
                break;
               // _BRANCH_UNREACHABLE();
            }

        }

        // throw mayble?
        return Null();

    }



    inline Value storeSubscript(const char*, const Value& value, const Value& index, const Value& to_store) {
        ValueType t = value.type;

        switch(t) {
            case ValueType::Array: {
                ObjArray* obj_arr = obj_cast<ObjArray*>(value.obj.get_ptr());

                if(index.type != ValueType::Number) {
                    throw RuntimeException("Index not a Number");
                }

                // TODO: CAST TO SIZE_T ?
                num_type index_num = index.num.n;

                if(index_num >= obj_arr->size()) {
                    throw RuntimeException("Index RuntimeError: Array not large enough");
                }

                obj_arr->insert(index_num, to_store);

                return to_store;
            }
            default: {
                // TODO: throw exception or assert?
                break;
            }
        }

        return Null();
    }

    inline Value storeMember(const char*, const Value& value, size_t member_offset, const Value& to_store) {
        ValueType t = value.type;

        switch(t) {
            case ValueType::Namespace: {
                ObjNamespace* _namespace = value._cast_namespace_ptr();

                _namespace->insert(member_offset, to_store);

                // return Null();
                return to_store;
            }
            default: {
                // TODO: throw exception or assert?
                break;
            }
        }

        return Null();

    }


    inline Value getMember(const char* message, const Value& value, size_t member_offset) {

        ValueType t = value.type;

        switch(t) {
            case ValueType::String: {
                ObjString* obj_str = obj_cast<ObjString*>(value.obj.get_ptr());

                MemberFunctions::offset_table& string_members = obj_str->context->member_functions.string_members;

                MemberFunctions::offset_table::iterator entry = string_members.find(member_offset);

                if(entry != string_members.end()) {
                    return FunctionBind(value.obj, entry->second);
                }

                // TODO: THROW message?
                // return FunctionBind();
                return Null();

            }
            case ValueType::Array: {
                ObjArray* obj_arr = obj_cast<ObjArray*>(value.obj.get_ptr());

                MemberFunctions::offset_table& array_members = obj_arr->context->member_functions.array_members;

                MemberFunctions::offset_table::iterator entry = array_members.find(member_offset);

                if(entry != array_members.end()) {
                    return FunctionBind(value.obj, entry->second);
                }

                // TODO: THROW message?
                // return FunctionBind();
                return Null();

            }
            case ValueType::HashTable: {
                break;
            }
            case ValueType::Namespace: {
                ObjNamespace* _namespace = obj_cast<ObjNamespace*>(value.obj.get_ptr());

                namespace_look_up_table::iterator entry = _namespace->find(member_offset);

                if(entry != _namespace->end()) {
                    // COPY CONSTRUCTOR INVOKED HERE
                    return entry->second;
                }

                return Null();
            }
            default: {
                // TODO: THROW message
                break;
            }
        }

        return Null();

    }


    // TODO: Refactor the quotes parameter logic as it adds up to the recursion frame stack
    Value printValue(OsStream& O, const Value& value, bool is_escaped) {
        ValueType t = value.type;

        switch(t) {
            case ValueType::Number: {

                long result;

                // This is the temporary fix for the 1e+08 notation.

                if(try_double_to_long(value.num.n, &result)) {
                    O << result;
                } else {
                    O << std::to_string(value.num.n);
                }

                break;

            }
            case ValueType::Boolean: {
                O << (value.boolean._bool ? "true" : "false");
                break;
            }
            case ValueType::String: {
                ObjString* obj_str = obj_cast<ObjString*>(value.obj.get_ptr());

                if(is_escaped) {
                    O << escaped(obj_str->base_string());

                } else {
                    O << obj_str->base_string();
                }

                break;
            }
            case ValueType::Array: {
                ObjArray* obj_arr = obj_cast<ObjArray*>(value.obj.get_ptr());

                O << '[';
                for(size_t i = 0; i < obj_arr->size(); i++) {
                    printValue(O, obj_arr->at(i), true);
                    if(i < (obj_arr->size() - 1) ) {
                        O << ", ";
                    }
                }
                O << ']';

                break;
            }

            case ValueType::HashTable: {
                ObjHashTable* obj_hash_table = obj_cast<ObjHashTable*>(value.obj.get_ptr());

                size_t i = 0;
                O << '{';

                for(auto start = obj_hash_table->begin(); start != obj_hash_table->end(); start++) {

                    printValue(O, start->first, true);
                    O << ": ";
                    printValue(O, start->second, true);

                    if(i < (obj_hash_table->size() - 1) ) {
                        O << ", ";
                    }

                    i++;

                }

                O << '}';

                break;

            }
            case ValueType::Namespace: {
                ObjNamespace* obj_namespace = obj_cast<ObjNamespace*>(value.obj.get_ptr());
                O << '<';

                O << "namespace at ";

                O << obj_namespace;

                O << '>';

                break;
            }
            case ValueType::Function: {
                ObjFunction* func = value.func;

                O << '<';
                O << "built-in function at ";
                O << func;
                O << '>';

                break;
            }
            case ValueType::ByteCodeSectionFunc: {
                ByteCodeGenerator::ByteCodeSection* func_section = value.func_section;

                O << '<';

                O << "function at ";

                // O << func_section->section_name;

                O << func_section;

                O << '>';

                break;
            }
            case ValueType::Lambda: {
                ObjLambda* obj_lambda = obj_cast<ObjLambda*>(value.obj.get_ptr());

                O << '<';

                O << "lambda at ";

                O << obj_lambda;

                O << '>';

                break;
            }
            case ValueType::Null: {
                O << "null";
                break;
            }
            default: {
                O << "Cannot Print This Object";
                break;
            }
        }

        // TODO: Is this needed?
        O.flush();

        return Null();

    }

    Value printValueLn(OsStream& O, const Value& value) {
        printValue(O, value);
        O << '\n';
        return Null();
    }


    String ValueToStdString(const Value& value) {
        std::stringstream ss;

        printValue(ss, value);

        return ss.str();
    }

}


// Hash Table Utilities Requirements | Definitions
inline std::size_t std::hash<DeclAPI::Value>::operator()(const DeclAPI::Value& v) const noexcept
{
    using namespace DeclAPI;

    // Hashable Types: Boolean, Number, String
    switch (v.type) {
        case ValueType::Boolean: {
            return std::hash<bool>{}(v.boolean._bool);
        }
        case ValueType::Number: {
            return std::hash<double>{}(v.num.n);
        }
        case ValueType::String: {
            ObjString* str = obj_cast<ObjString*>(v.obj.get_ptr());
            // The reason this is possible since the std::hash picks up the allocator template argument.
            // template< class A >
            // struct hash<std::basic_string<char, std::char_traits<char>, A>>;
            // For more, see https://en.cppreference.com/cpp/string/basic_string/hash
            return std::hash<DeclString>{}(str->base_string());
        }
        default: {
            break;
        }

    }

    // TODO: Throw an exception somehow?

    return 0;
}


#endif
