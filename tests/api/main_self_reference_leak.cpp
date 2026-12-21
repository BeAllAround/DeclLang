#include <iostream>
#include <string>
#include <vector>
#include <sstream>

#include <cassert>

#define DECL_COMPILER_VERBOSE

#define DECL_LOG_INFO

// #define TEST_SECTION_CPU_TIME_USED

#include <decl/lib/Utility.hpp>


#define DECL_CYCLE_COLLECT

#include <decl/lib/DeclAPI.hpp>

#include <decl/lib/AstParser.hpp>

#include <decl/lib/ByteCodeGenerator.hpp>


using namespace DeclAPI;


#ifdef DECL_CYCLE_COLLECT
// Example Usage | Cycle Collector for circular references for the Reference Counting Implementation
static CustomMemoryManagement::CycleCollectGuard collect_guard;
#endif


int main()
{

    {

    Context* main_context;

    auto shrd_context = makeUniqueContext();
    main_context = obj_cast<Context*>(shrd_context.get());
    setUpContext(main_context);
    setUpBuilts(main_context);
    assertm("Context Initialized", main_context->initialized == true);

    {
            Value arr = main_context->makeArray();

    }



    // The self-referencing (or cyclic reference) problem happens when an object holds a strong reference to itself—directly or indirectly through a chain of objects—so its reference count never drops to zero and it leaks memory.
    TEST_BLOCK("Bug | the (circular) self referencing: Cycle Collector") {

        /*
   // Busted by nested cross-referencing objects
  // Array + Namespace cross-referencing one another
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0)

    decl n = namespace()


    arr[0] = n; // n: c: 2

    n.arr = arr // arr: c: 2

    n.n = n // n: c: 3


  )", makeNull(), [](const Value&, const Value&) { return true; });

        */
        {

        ObjArray* _arr_ptr;

        {
            Value arr = main_context->makeArray();


            assert(
                arr.type == ValueType::Array
            );

            ObjArray* arr_ptr = arr._cast_array_ptr();

            _arr_ptr = arr_ptr;


            // Self Reference
            arr_ptr->push(arr);

            arr_ptr->push(arr);

            Value namespace_01 = main_context->makeNamespace();

            // Ensure that the object hanging inside of the arr is cleaned up as well
            arr_ptr->push(
                namespace_01
            );

            storeMember(
                "",
                namespace_01,
                main_context->insert_if_not_and_get_symbol_offset("arr"),
                arr
            );

            storeMember(
                "",
                namespace_01,
                main_context->insert_if_not_and_get_symbol_offset("n"),
                namespace_01
            );

            std::cout << "_arr_ptr->ref_count #1: " << _arr_ptr->get_obj_address() << " " << _arr_ptr->ref_count() << std::endl;

            std::cout << "---------------------------------" << std::endl;


        } // End of Scope Lifetime

            std::cout << "_arr_ptr->ref_count #2: " << _arr_ptr->get_obj_address() << " " << _arr_ptr->ref_count() << std::endl;

        }



        { // More Complex Example with function binding

        ObjArray* _arr_ptr;
        ObjNamespace* _n_ptr;

        {
            Value arr = main_context->makeArray();


            Value namespace1 = main_context->makeNamespace();

            assert(
                arr.type == ValueType::Array &&
                namespace1.type == ValueType::Namespace
            );

            ObjArray* arr_ptr = arr._cast_array_ptr();

            _arr_ptr = arr_ptr;

            _n_ptr = namespace1._cast_namespace_ptr();

            arr_ptr->push(
                namespace1
            );

            size_t push_sym_offset = main_context->insert_if_not_and_get_symbol_offset("push"); 
            Value v_function_binding = getMember("LINE 429", arr, cacl_member_offset(push_sym_offset));

            storeMember(
                "",
                arr_ptr->at(0),
                main_context->insert_if_not_and_get_symbol_offset("fn"),
                v_function_binding
               // std::move(v_function_binding)
            );

            std::cout << "_arr_ptr->ref_count #3: " << _arr_ptr->ref_count() << std::endl;
            std::cout << "_n_ptr->ref_count #3: " << _n_ptr->ref_count() << std::endl;

            // std::cout << "---------------------------------" << std::endl;

        } // End of Scope Lifetime

        std::cout << "_arr_ptr->ref_count #4: " << _arr_ptr->ref_count() << std::endl;
        std::cout << "_n_ptr->ref_count #4: " << _n_ptr->ref_count() << std::endl;

        }

    }



    CustomMemoryManagement::cycle_collect();

    start_clean_up = true; // MUST BE SET TO TRUE IF USED WITHIN THE SCOPE OF CONTEXT

    }

    // Can be run more than once | OK
    CustomMemoryManagement::cycle_collect();
    CustomMemoryManagement::cycle_collect();


    return 0;
}