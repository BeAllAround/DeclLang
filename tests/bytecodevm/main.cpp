#include <iostream>
#include <string>
#include <vector>

#include <cassert>

#define DECL_COMPILER_VERBOSE

#define DECL_LOG_INFO


#define DECL_BYTE_CODE_EVAL_DEBUGGING_ENABLED_


#define DECL_CYCLE_COLLECT

#include <decl/lib/ByteCodeEval.hpp>


#ifdef DECL_CYCLE_COLLECT
// Example Usage | Cycle Collector for circular references for the Reference Counting Implementation
static CustomMemoryManagement::CycleCollectGuard collect_guard;
#endif


using namespace ByteCodeEval;


void displayByteCode(ProgramSegment& program_segment) {

  for(auto start = program_segment.begin(); start != program_segment.end(); start++) {
    const std::string& section_name = start->first;
    ByteCodeBuffer& bytecode = start->second.bytecode;
    
    // While displying the bytecode, also assert the index-based instruction offset
    size_t i = 0;
    std::cout << "section ." << section_name << std::endl;
    for(auto instruction = bytecode.begin(); instruction != bytecode.end(); instruction++) {

      std::cout << instruction->to_string_readable() << std::endl;

      assertm(
        "Offset must be index-based in order",
        instruction->offset == i
      );

      i++;
    }

  }

}

bool compareValues(const Value& left, const Value& right) {
    if(left.type != right.type) {
        return false;
    }

    // At this point, left.type == right.type already match
    if(left.type == ValueType::Number) {
        return left.get_num().n == right.get_num().n;
    }

    if(left.type == ValueType::Boolean) {
      return left.get_boolean()._bool == right.get_boolean()._bool;
    }

    if(left.type == ValueType::String) {
        ObjString* str_a =  obj_cast<ObjString*>(left.obj.get_ptr());
        ObjString* str_b =  obj_cast<ObjString*>(right.obj.get_ptr());

        return str_a->base_string() == str_b->base_string();
    }

    if(left.type == ValueType::Namespace) {
        ObjNamespace* namespace_a =  obj_cast<ObjNamespace*>(left.obj.get_ptr());
        ObjNamespace* namespace_b =  obj_cast<ObjNamespace*>(right.obj.get_ptr());

        return namespace_a == namespace_b;
    }

    if(left.type == ValueType::Array) {
        ObjArray* array_a =  obj_cast<ObjArray*>(left.obj.get_ptr());
        ObjArray* array_b =  obj_cast<ObjArray*>(right.obj.get_ptr());

        if(array_a->size() != array_b->size()) {
          return false;
        }

        for(size_t i = 0; i < array_a->size(); i++) {

          if(!compareValues(array_a->at(i), array_b->at(i))) {
            return false;
          }

        }

        return true;
    }

    if(left.type == ValueType::Function) {
        ObjFunction* function_a = left.func;
        ObjFunction* function_b = right.func;

        return function_a == function_b;
    }

    return left.type == right.type;
}

static int tests_passed = 0;

#define TEST_DECL_PROGRAM_AND_COMPARE(SOURCE_CODE, VALUE, COMPARE_EXPR) ({ \
  /* All blocks must be released at the start of the standard Decl Program */ \
  assertm("Decl Blocks must equal to 0", \
              decl_blocks.size() == 0 \
  );    \
  TEST_STANDARD_DECL_PROGRAM_AND_COMPARE(SOURCE_CODE, VALUE, COMPARE_EXPR); \
  /* All blocks must be released following the execution of the standard Decl Program with no circular references */ \
  /* This means Context with its built-ins is already freed too - at this point. */ \
  assertm("Decl Blocks must equal to 0", \
              decl_blocks.size() == 0  \
  );    \
}) \

#define TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(SOURCE_CODE, VALUE, COMPARE_EXPR) ({ \
  TEST_STANDARD_DECL_PROGRAM_AND_COMPARE(SOURCE_CODE, VALUE, COMPARE_EXPR); \
  assertm("Decl Blocks won't be empty in this case",  \
    /* NOTE: Any Decl Obj* being ObjString, ObjArray, ObjNamespace, ObjHashTable when not cleaned up by reference counting - leaves the respective container unreleased (ObjBase::container_ref).  */                \
    /* So these will exist at the same time. */ \
    decl_blocks.size() != 0  \
  );    \
}) \

#define TEST_STANDARD_DECL_PROGRAM_AND_COMPARE(SOURCE_CODE, VALUE, COMPARE_EXPR) ({ \
([]() {  \
    /* SETTING UP CONTEXT */                                                  \
    UniquePtr<Context> shrd_context = makeUniqueContext();                    \
    Context* context = obj_cast<Context*>(shrd_context.get());                \
    setUpContext(context);                                                    \
    setUpBuilts(context);                                                     \
                                                                              \
    /* SETTING UP AST PARSER AND ERROR HANDLING */                            \
    AstGenerator ast_generator;                                               \
    NodeParser node_parser;                                                   \
                                                                              \
    const std::string& source_code = (SOURCE_CODE);                           \
                                                                              \
    ast_generator.set_source(source_code.c_str());                            \
    ast_generator.attach_context(context);                                    \
                                                                              \
    assertm("Block Stack Empty", ast_generator.block_stack.size() == 0);      \
    SmartASTNode ast_root = ast_generator.parse();                            \
    assertm("Block Stack Cleared", ast_generator.block_stack.size() == 0);    \
                                                                              \
    const auto& errors = ast_generator.get_syntax_errors();                   \
                                                                              \
    if (errors.size() != 0) {                                                 \
      Logger::info("----------START ERROR----------");                       \
    }                                                                         \
                                                                              \
    for (size_t i = 0; i < errors.size(); i++) {                              \
      const SyntaxError& syntax_error = errors[i];                            \
      Logger::info(syntax_error.get_error());                                 \
    }                                                                         \
                                                                              \
    if (errors.size() != 0) {                                                 \
      Logger::info("----------END ERROR----------");                         \
    }                                                                         \
                                                                              \
    std::string result = node_parser.node_to_string(ast_root);               \
    Logger::info(result);                                                     \
                                                                              \
    assertm("Must NOT Contain Errors", errors.size() == 0);                   \
                                                                              \
    /* SETTING UP BYTECODE GENERATOR */                                       \
    Generator bytecode_generator = Generator();                               \
    std::string err_message;                                                  \ 
    bytecode_generator.attach_context(context);                               \
                                                                              \
    Value value_to_cmp = (VALUE);                                             \
                                                                              \
    assertm("Program Segment MUST be main",                                   \
            bytecode_generator.current_program_segment == "main");                \
                                                                              \
    bytecode_generator.generateProgram(ast_root);                             \
                                                                              \
    assertm("Following bytecode generation, program Segment MUST be main",    \
            bytecode_generator.current_program_segment == "main");                \
                                                                              \
    ProgramSegment& program_segment = bytecode_generator.program_segment;    \
    displayByteCode(program_segment);                                         \
                                                                              \
    /* SETTING UP VIRTUAL MACHINE */                                          \
    ByteCodeVM virtual_machine;                                               \
    virtual_machine.attach_context(context);                                  \
                                                                              \
    assertm("Program_segment MUST NOT BE EMPTY",                              \
            program_segment.size() != 0);                                     \
                                                                              \
    virtual_machine.set_up_main_section(&program_segment["main"]);                 \
                                                                              \
    virtual_machine.set_up_other_sections(program_segment);                \
                                                                              \
    assertm("Program VM Stack MUST be 1 - main_section",                      \
            virtual_machine.vm_stack.size() == 1);                            \
                                                                              \
    assertm("Program Stack MUST be 1 - MAIN (TOP-LEVEL) Program",             \
            virtual_machine.scope_stack.size() == 1);                         \
                                                                              \
    assertm("Main Program Stack Machine Empty",                               \
            virtual_machine.vm_stack.back().stack_machine.size() == 0);       \
                                                                              \
    virtual_machine.execute();                                                \
                                                                              \
    assertm("Ensure that it is NOT throw", !virtual_machine.is_thrown);       \
    assertm("Following execution, program VM Stack MUST be 1",                \
            virtual_machine.vm_stack.size() == 1);                            \
    VMFrame& current_vmframe = virtual_machine.vm_stack.back();               \
                                                                              \
    assertm("Following execution, MAIN Program Stack Machine MUST be empty and current bytecode position must match the end of the bytecode section",  \
            current_vmframe.stack_machine.size() == 0);                       \
    assertm("Following execution, MAIN Program Stack Machine MUST be empty and current bytecode position must match the end of the bytecode section",  \
            current_vmframe.current_bytecode_pos == current_vmframe.get_end_of_bytecode());              \
                                                                              \
    assertm("Following execution, MAIN Program Scope MUST be 1",              \
            virtual_machine.scope_stack.size() == 1 &&                        \
            virtual_machine.scope_stack.back().scope_whence ==                \
                RuntimeScopeWhence::TOP_LEVEL);                               \
                                                                              \
    virtual_machine.clear_main_program();                                     \
                                                                              \
    std::cout << "Interpreter Output: ";                                      \
    printValueLn(std::cout, virtual_machine.last_main_value);                 \
    std::cout << "To match: ";                                                \
    printValueLn(std::cout, value_to_cmp);                                    \
                                                                              \
    assertm(                                                                  \
        "Ouput Matches",                                                      \
        (COMPARE_EXPR)(virtual_machine.last_main_value, value_to_cmp)         \
    );                                                                        \
    tests_passed++;                                                           \
}()); \
})

// When using this macro for testing, the program MUST THROW
#define TEST_DECL_PROGRAM_AND_COMPARE_THROW(SOURCE_CODE, VALUE, COMPARE_EXPR) ({ \
([]() {  \
    /* SETTING UP CONTEXT */                                                  \
    UniquePtr<Context> shrd_context = makeUniqueContext();                    \
    Context* context = obj_cast<Context*>(shrd_context.get());                \
    setUpContext(context);                                                    \
    setUpBuilts(context);                                                     \
                                                                              \
    /* SETTING UP AST PARSER AND ERROR HANDLING */                            \
    AstGenerator ast_generator;                                               \
    NodeParser node_parser;                                                   \
                                                                              \
    const std::string& source_code = (SOURCE_CODE);                           \
                                                                              \
    ast_generator.set_source(source_code.c_str());                            \
    ast_generator.attach_context(context);                                    \
                                                                              \
    assertm("Block Stack Empty", ast_generator.block_stack.size() == 0);      \
    SmartASTNode ast_root = ast_generator.parse();                            \
    assertm("Block Stack Cleared", ast_generator.block_stack.size() == 0);    \
                                                                              \
    const auto& errors = ast_generator.get_syntax_errors();                   \
                                                                              \
    if (errors.size() != 0) {                                                 \
      Logger::info("----------START ERROR----------");                       \
    }                                                                         \
                                                                              \
    for (size_t i = 0; i < errors.size(); i++) {                              \
      const SyntaxError& syntax_error = errors[i];                            \
      Logger::info(syntax_error.get_error());                                 \
    }                                                                         \
                                                                              \
    if (errors.size() != 0) {                                                 \
      Logger::info("----------END ERROR----------");                         \
    }                                                                         \
                                                                              \
    std::string result = node_parser.node_to_string(ast_root);               \
    Logger::info(result);                                                     \
                                                                              \
    assertm("Must NOT Contain Errors", errors.size() == 0);                   \
                                                                              \
    /* SETTING UP BYTECODE GENERATOR */                                       \
    Generator bytecode_generator = Generator();                               \
    std::string err_message;                                                  \
    bytecode_generator.attach_context(context);                               \
                                                                              \
    Value value_to_cmp = (VALUE);                                             \
                                                                              \
    assertm("Program Segment MUST be main",                                   \
            bytecode_generator.current_program_segment == "main");                \
                                                                              \
    bytecode_generator.generateProgram(ast_root);                             \
                                                                              \
    assertm("Following bytecode generation, program Segment MUST be main",    \
            bytecode_generator.current_program_segment == "main");                \
                                                                              \
    ProgramSegment& program_segment = bytecode_generator.program_segment;    \
    displayByteCode(program_segment);                                         \
                                                                              \
    /* SETTING UP VIRTUAL MACHINE */                                          \
    ByteCodeVM virtual_machine;                                               \
    virtual_machine.attach_context(context);                                  \
                                                                              \
    assertm("Program_segment MUST NOT BE EMPTY",                              \
            program_segment.size() != 0);                                     \
                                                                              \
    virtual_machine.set_up_main_section(&program_segment["main"]);                 \
                                                                              \
    virtual_machine.set_up_other_sections(program_segment);                \
                                                                              \
    assertm("Program VM Stack MUST be 1 - main_section",                      \
            virtual_machine.vm_stack.size() == 1);                            \
                                                                              \
    assertm("Program Stack MUST be 1 - MAIN (TOP-LEVEL) Program",             \
            virtual_machine.scope_stack.size() == 1);                         \
                                                                              \
    assertm("Main Program Stack Machine Empty",                               \
            virtual_machine.vm_stack.back().stack_machine.size() == 0);       \
                                                                              \
    virtual_machine.execute();                                                \
                                                                              \
    assertm("Following the thrown value, The VM Stack MUST be 0",             \
            virtual_machine.vm_stack.size() == 0);                            \
                                                                              \
                                                                              \
    assertm("Following the thrown value, MAIN Program Scope MUST be 0", /* even the main (top-level must be cleared)*/       \
            virtual_machine.scope_stack.size() == 0);                         \
                                                                              \
                                                                              \
    assertm("Virtual Machine must throw",  \
            virtual_machine.is_thrown == true                                 \
          );                                                                  \
    std::cout << "Interpreter Throws: ";                                      \
    printValueLn(std::cout, virtual_machine.thrown_value);                    \
    std::cout << "To match: ";                                                \
    printValueLn(std::cout, value_to_cmp);                                    \
        \
    assertm(                                                                  \
        "Ouput Matches the value thrown",                                     \
        (COMPARE_EXPR)(virtual_machine.thrown_value, value_to_cmp)         \
    );                                                                        \
    tests_passed++;                                                           \
}()); \
})

#define make_arr context->makeArray
#define num makeNumber

#define make_str(str) context->makeString(String(str))

int main() {

    // Code Block intended for simple try runs
    TEST_BLOCK("Simple runs") {

      /*
      TEST_DECL_PROGRAM_AND_COMPARE(R"(

        decl i = 0;

        while(i < 10) {

          i = i + 1
          break
        }

        i

      )", makeNumber(1), compareValues);
      */

      /*
      TEST_DECL_PROGRAM_AND_COMPARE(R"(

        decl d = 1

        decl c = lambda(a, b) {
            return a + b + d
        }


        c(1, 2)

      )", makeNumber(4), compareValues);
      */



    }



    TEST_BLOCK("ByteCodeEval | VMEval OK")
    {

      // Empty Program OK
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
      
      )", makeNull(), compareValues);

      // Division OK #1
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        1 / 2
      )", makeNumber(0.5), compareValues);

      // Division OK #2
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        1 / 1000
      )", makeNumber(0.001), compareValues);


      // Less than
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        1 < 2
      )", makeBoolean(true), compareValues);

      // LessthanEqualTo
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        2 <= 2
      )", makeBoolean(true), compareValues);

      // EqualTo
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        2 == 2
      )", makeBoolean(true), compareValues);

      // NotEqualTo
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        2 != 2
      )", makeBoolean(false), compareValues);

      // Greaterthan
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        3 > 2
      )", makeBoolean(true), compareValues);

      // GreaterthanEqualTo
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        3 >= 2
      )", makeBoolean(true), compareValues);


      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        func func1(a, b) {
          return a + b
        }

        3 * 5 + 3 * 6


        func1(1, 3)

        func1(2+3, 4+8*10)

      )", makeNumber(89), compareValues);

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl c = 2;

        c
      )", makeNumber(2), compareValues);

      // Assignment Expression evaluates to the "assigned" expression
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl c = 2;

        c = 3
      )", makeNumber(3), compareValues);

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl c = 2;

        if(c == 2) {
          c = 3
        }

        c
      )", makeNumber(3), compareValues);

      // Global Assign does not conflict with the local assign
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl c = 2;

        if(c == 2) {
          decl c = 3

          c = 1

        }

        c
      )", makeNumber(2), compareValues);

      TEST_DECL_PROGRAM_AND_COMPARE(R"(

        decl arr = array()

        decl c = 2;

        if(c == 2) {
          decl c = 3

          c = 1
          arr.push(c)

        }

        arr.push(c)

        arr
      )", make_arr({ num(1), num(2) }), compareValues);

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl c = 2;

        c = 3 + 2
      )", makeNumber(5), compareValues);

      // Chaining Assignment Expression - right associativity check
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl b = 0;
        decl c = 0;

        b = c = 2

        array(b, c)
      )", make_arr({ num(2), num(2) }), compareValues);

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl a = 1;
        decl b = 0;
        decl c = 0;

        a = b = c = 20

        array(a, b, c)
      )", make_arr({ num(20), num(20), num(20) }), compareValues);

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl a = 1;
        decl b = 0;
        decl c = 0;

        a = b = c = 20
      )", makeNumber(20), compareValues);

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        1 || 2
      )", makeNumber(1), compareValues);


      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        0 || 2
      )", makeNumber(2), compareValues);


      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        0 && 2
      )", makeNumber(0), compareValues);


      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        1 && 2
      )", makeNumber(2), compareValues);


      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        1 && 2 && 3
      )", makeNumber(3), compareValues);


      TEST_BLOCK("Function Scope: Lexical Scope | Globals") {

        // Lookup the global variable - doesn't rely on the name resolution
        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          decl x = 1

          func f() {
            return x
          }

          func g() {
            decl x = 2
            return f()
          }

          g()
        )", makeNumber(1), compareValues);


        // Global Variable Overriden
        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          decl x = 1

          func f() {
            x = 4
            return x
          }

          func g() {
            decl x = 2
            return f()
          }

          array(g(), x)
        )", make_arr({ num(4), num(4) }), compareValues);


  // 1. a function reads the global, not the caller's local of the same name
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 1

    func f() {
      return x
    }

    func g() {
      decl x = 2
      return f()
    }

    g()
  )", makeNumber(1), compareValues);

  // 2. a function NAME is not shadowed by a local of the same name in some caller
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f() {
      return 1
    }

    func g() {
      return f()
    }

    func h() {
      decl f = 99
      return g()
    }

    h()
  )", makeNumber(1), compareValues);

  // 3. assigning a global from a function while the caller has a local of the same name
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl count = 0

    func inc() {
      count = count + 1
    }

    func run() {
      decl count = 100
      inc()
      inc()
      return count
    }

    array(run(), count)
  )", make_arr({num(100), num(2)}), compareValues);

  // 4. a block at the top level declares the same name: the function still reads the global
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 1
    decl r = 0

    func f() {
      return x
    }

    if (1) {
      decl x = 2
      while (1) {
        decl x = 3
        r = f()
        break
      }
    }

    r
  )", makeNumber(1), compareValues);

  // 5. the global is declared after the function is defined
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f() {
      return x
    }

    decl x = 7

    f()
  )", makeNumber(7), compareValues);

  // 6. a parameter shadows the global; the global is untouched
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 100

    func f(x) {
      return x + 1
    }

    array(f(5), x)
  )", make_arr({num(6), num(100)}), compareValues);

  // 7. a local in a function shadows the global only inside that function
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 100

    func f() {
      decl x = 2
      return x
    }

    array(f(), x)
  )", make_arr({num(2), num(100)}), compareValues);

  // 8. a local of the same name in every frame of a recursion; a helper still reads the global
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl depth = 1000

    func read_depth() {
      return depth
    }

    func down(n) {
      decl depth = n
      if (n < 1) {
        return read_depth()
      }
      return down(n - 1)
    }

    down(3)
  )", makeNumber(1000), compareValues);

  // 9. a lambda created inside a function loads the global, not the caller's local
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 1

    func make() {
      return lambda() {
        return x
      }
    }

    func run() {
      decl x = 2
      decl f = make()
      return f()
    }

    run()
  )", makeNumber(1), compareValues);

  // 10. a lambda calls a global function while a caller has a local of the same name
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func helper() {
      return 1
    }

    decl h = lambda() {
      return helper()
    }

    func run() {
      decl helper = 5
      return h()
    }

    run()
  )", makeNumber(1), compareValues);

  // 11. a global array is mutated through a function while the caller has its own array of the same name
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func add(v) {
      log.push(v)
    }

    func run() {
      decl log = array()
      add(1)
      log.push(2)
      return log
    }

    array(run(), log)
  )", make_arr({ make_arr({ num(2) }), make_arr({ num(1) }) }), compareValues);

  // 12. a catch parameter named like a global does not change what a called function reads
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl e = 100
    decl r = 0

    func show() {
      return e
    }

    try {
      throw 1
    } catch (e) {
      r = show()
    }

    array(r, e)
  )", make_arr({num(100), num(100)}), compareValues);

  // 13. a function reads a global that a caller's block shadows, three frames up
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl v = 10

    func leaf() {
      return v
    }

    func mid() {
      decl v = 20
      if (1) {
        decl v = 30
        return leaf()
      }
    }

    func top() {
      decl v = 40
      return mid()
    }

    top()
  )", makeNumber(10), compareValues);

  // 14. the same global read by many frames in a recursion, each with a different parameter
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl base = 5

    func sum(n) {
      if (n < 1) {
        return base
      }
      return n + sum(n - 1)
    }

    sum(4)
  )", makeNumber(15), compareValues);

  // 15. a function and a global variable that happen to share parameter and global names
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl n = 1000

    func f(n) {
      return n * 2
    }

    func g() {
      return n
    }

    array(f(3), g(), f(g()))
  )", make_arr({num(6), num(1000), num(2000)}), compareValues);

  // Ensure No Conflicts | Overriding builtins in a local scope OK
  // TODO: Maybe we forbid this at compile time?
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func g() {
      decl array = 1
      return array
    }

    array(g()) // Can still make an array
  )", make_arr({ num(1) }), compareValues);

      }


      TEST_BLOCK("Function Calls and Recursion Tests") {

        // Simple Recursion
        TEST_DECL_PROGRAM_AND_COMPARE(R"(

          func func1(a) {
            if(a == 10) {
              return 0
            }

            return func1(a+1) + 1
          }

          func1(0);

        )", makeNumber(10), compareValues);



        // Factorial Function
        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          func factorial_recursive(n) {
            if( n <= 1 ) {
              return 1
            }
            return n * factorial_recursive(n - 1)
          }

          factorial_recursive(5)
        )", makeNumber(120), compareValues);

        // return 0;

        // Function Returns out of the while loop
        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          func func1(a) {
            while(1) {
              return a;
            }
          }

          func1(10);
        )", makeNumber(10), compareValues);


        // Function Returns out of the while loop + If Statement
        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          func func1(a) {
            while(1) {
              if(1) {
                return a + 1;
              }
            }
          }

          func1(15);
        )", makeNumber(16), compareValues);

        // Function with no arguments returns
        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          func func1() {
            return 11;
          }

          func1();
        )", makeNumber(11), compareValues);

        // Function with no arguments returns
        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          func func1() {
            return 11;
          }

          func1();
        )", makeNumber(11), compareValues);
        
        // Function with no return OK and returns Null
        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          func func1() {
          }

          func1();
        )", makeNull(), compareValues);

        // TRY_NO_THROW_JUMP EDGE CASE
        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          func func1() {
            try {
            } catch(e) {
            }
          }

          func1();
        )", makeNull(), compareValues);

        // Left-to-Right Evalution of Function Arguments
        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          decl a = 0

          func func1(b) {
            a = b
          }

          array(func1(3), a)
        )", make_arr({makeNull(), num(3)}), compareValues);


      }

      TEST_BLOCK("Built-in Functions OK") {

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          namespace()
        )", context->makeNamespace(), [](const Value& left, const Value& right) {
          return left.type == right.type;
        });

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          array()
        )", context->makeArray(), compareValues);

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          array(1)
        )", context->makeArray({makeNumber(1)}), compareValues);

      }

TEST_BLOCK("Nested Calls") {

  // the basic shape: each argument lands in the right slot
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func func1(a, b) { return a * 100 + b }
    func func2(a, b) { return a * 10 + b }
    func func3() { return 3 }
    func func4() { return 4 }

    func1(func2(2, func3()), func4())
  )", makeNumber(2304), compareValues);

  // evaluation order: innermost first, arguments left to right
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func func1(a, b) {
      log.push(1)
      return a + b
    }
    func func2(a, b) {
      log.push(2)
      return a + b
    }
    func func3() {
      log.push(3)
      return 3
    }
    func func4() {
      log.push(4)
      return 4
    }

    func1(func2(2, func3()), func4())

    log
  )", make_arr({num(3), num(2), num(4), num(1)}), compareValues);

  // same function at several depths: parameters must not overwrite each other
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func sub(a, b) { return a - b }

    sub(sub(100, sub(30, 5)), sub(sub(20, 4), 6))
  )", makeNumber(65), compareValues);

  // a call result used as the function being called
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func add(a, b) { return a + b }
    func get_add() { return add }
    func two() { return 2 }

    get_add()(two(), get_add()(3, two()))
  )", makeNumber(7), compareValues);

  // temporaries to the left of a nested call must survive it
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func id(x) { return x }
    func add(a, b) { return a + b }

    array(1, id(2), add(id(3), id(4)), 5)
  )", make_arr({num(1), num(2), num(7), num(5)}), compareValues);

  // START: Stack cleared #112 issue:)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func func3() {
      throw 33
    }

    try {
      1 + func3()
    } catch(e) {
      log.push(e)
    }

    log
  )", make_arr({num(33)}), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func func3() {
      throw 33
    }

    try {
      (1 || 2) + func3()
    } catch(e) {
      log.push(e)
    }

    log
  )", make_arr({num(33)}), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func func3() {
      throw 33
    }

    11 || 3 && 5 && 34
    try {
      1 + func3()
    } catch(e) {
      log.push(e)
    }

    log
  )", make_arr({num(33)}), compareValues);

  // #112: Temporaries cleared on the stack while a funciton throws through them
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func boom() { throw 1 }

    decl i = 0

    while (i < 10) {
      i = i + 1
      try {
        array(1, boom())
      } catch(e) {
      }
    }

    i
  )", num(10), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func boom () {
      throw 7
    }

    decl r = 0

    try {
      r = array(1, 2, 3, boom(), 5)
    } catch (e) {
      r = e + 3
    }

    r + 3 // Normal execution continued
  )", makeNumber(13), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func boom() { throw 1 }

    decl i = 0

    while (i < 10) {
      try {
        i = i + 1
        array(1, boom())
      } catch(e) {
      }
    }

    i
  )", num(10), compareValues);

  // Throw in an inner argument: later arguments and outer calls never run
  // Stack cleared #112 issue:)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func func1(a, b) {
      log.push(1)
      return 0
    }
    func func2(a, b) {
      log.push(2)
      return 0
    }
    func func3() {
      log.push(3)
      throw 33
    }
    func func4() {
      log.push(4)
      return 0
    }

    try {
      func1(func2(2, func3()), func4())
    } catch(e) {
      log.push(e)
    }

    log
  )", make_arr({num(3), num(33)}), compareValues);

  // END: Stack cleared #112 issue:)


  // catch inside an argument: the outer call continues normally
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func boom() { throw 5 }
    func safe() {
      try {
        boom()
      } catch(e) {
        return e
      }
    }
    func add(a, b) { return a + b }

    add(add(1, safe()), safe())
  )", makeNumber(11), compareValues);


// several pending temporaries, repeated so leftovers pile up
// The alive variable is there to verify that the #112 issue is fully resolved.
TEST_DECL_PROGRAM_AND_COMPARE(R"(
  func boom() { throw 1 }
  func add(a, b) { return a + b }

  decl alive = 0
  decl i = 0
  decl sum = 0

  while (i < 100) {
    i = i + 1
    alive = 10
    try {
      array(1, 2, add(3, 4 + boom()))
    } catch(e) {
      sum = sum + e
    }
  }
  array(alive, sum)
)", make_arr({num(10), num(100)}), compareValues);

// values pushed BEFORE an inner try must survive its unwind
TEST_DECL_PROGRAM_AND_COMPARE(R"(
  func boom() { throw 5 }
  func safe() {
    try {
      2 + boom()
    } catch(e) {
      return e
    }
  }

  array(10, 20 + safe())
)", make_arr({num(10), num(25)}), compareValues);

}



      TEST_BLOCK("Complex If Control Flow Nested Tests") {

// ---------- Basic nesting ----------
// Empty Body
TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl x = 6;

  if (0) {
  }

  x
)", makeNumber(6), compareValues);

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl x = 0;

  if (1) {
    if (1) {
      x = 5
    }
  }

  x
)", makeNumber(5), compareValues);

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl x = 0;

  if (1) {
    if (0) {
      x = 5
    }
    x = x + 1
  }

  x
)", makeNumber(1), compareValues);

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl x = 0;

  if (0) {
    if (1) {
      x = 5
    }
  }

  x
)", makeNumber(0), compareValues);

// ---------- Nested ifs + logical conditions + side effects ----------

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl a = 0;
  decl b = 0;
  decl c = 0;

  if (1 && 1) {
    a = 1;
    if (0 || 1) {
      b = 2;
      if (1 && 0) {
        c = 3
      }
    }
  }

  array(a, b, c)
)", context->makeArray({makeNumber(1), makeNumber(2), makeNumber(0)}),
    compareValues);


TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl a = 0;
  decl b = 0;

  if ((a = 1) && 0) {
    b = 10
  }

  if (a == 1 || (b = 20)) {
    b = b + 1
  }

  array(a, b)
)", context->makeArray({makeNumber(1), makeNumber(1)}), compareValues);   // a=1, the (b=20) is skipped, then b becomes 1

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl x = 0;
  decl y = 0;
  decl z = 0;

  if (1) {
    if (x == 0 && (y = 5)) {
      if (y == 5 || (z = 9)) {
        z = 3
      }
    }
  }

  array(x, y, z)
)", make_arr({num(0), num(5), num(3) }), compareValues);   // y=5, z=3, the (z=9) skipped

// ---------- Deeper nesting with mixed short-circuit ----------

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl p = 0;
  decl q = 0;
  decl r = 0;
  decl s = 0;

  if (1 || (p = 1)) {
    if (0 && (q = 2)) {
      r = 3
    } 
    if (1 && (s = 4)) {
      r = r + 1
    }
  }

  array(p, q, r, s)
)", make_arr({num(0), num(0), num(1), num(4) }), compareValues);   // p=0, q=0, r=1, s=4

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl a = 0;
  decl b = 0;
  decl c = 0;

  if (0) {
    a = 1
  }
  if (1) {
    if (0) {
      b = 2
    }
    if (1) {
      if (0) {
        c = 3
      }
      c = 4
    }
  }

  array(a, b, c)
)", make_arr({num(0), num(0), num(4) }), compareValues);

// ---------- Condition side effects that must be skipped by nesting ----------

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl x = 0;
  decl y = 0;

  if (1) {
    if (0 || (x = 10)) {
      if (1 && (y = 20)) {
        y = y + 1
      }
    }
  }

  array(x, y)
)", make_arr({num(10), num(21)}), compareValues);

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl x = 0;
  decl y = 0;

  if (1) {
    if (1 && 0 || (x = 10)) {
      if (0 || (y = 7)) {
        y = y + 1
      }
    }
  }

  array(x, y)
)", make_arr({num(10), num(8)}), compareValues);

      }

      TEST_BLOCK("Complex Precedence and Short-circuit jumps") {
        // ---------- Pure chains (value + short-circuit) ----------

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          1 && 2 && 3 && 4 && 5 || 0
        )", makeNumber(5), compareValues);

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          1 && 2 && 3 && 4 && 0 || 10
        )", makeNumber(10), compareValues);

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          1 && 0 && 3
        )", makeNumber(0), compareValues);

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          0 || 0 || 4
        )", makeNumber(4), compareValues);

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          1 || 2 || 3
        )", makeNumber(1), compareValues);

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          0 && 1 || 2
        )", makeNumber(2), compareValues);

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          1 && 0 || 2 && 3
        )", makeNumber(3), compareValues);

        // ---------- Short-circuit must skip side effects ----------

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          decl x = 10;
          1 || (x = 99);
          x
        )", makeNumber(10), compareValues);

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          decl x = 10;
          0 && (x = 99);
          x
        )", makeNumber(10), compareValues);

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          decl x = 10;
          0 || (x = 99);
          x
        )", makeNumber(99), compareValues);

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          decl x = 10;
          1 && (x = 99);
          x
        )", makeNumber(99), compareValues);

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          decl a = 0;
          decl b = 0;
          decl c = 0;

          1 || (a = 1) || (b = 1);
          0 && (c = 1);

          array(a, b, c)
        )", make_arr({num(0), num(0), num(0)}), compareValues);

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl a = 0;
        decl b = 0;

        (1 && (a = 5)) || (b = 7);

        array(a, b)
      )", make_arr({num(5), num(0)}), compareValues);

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl a = 0;
        decl b = 0;

        (0 && (a = 5)) || (b = 7);
        array(a, b)
      )", make_arr({num(0), num(7)}), compareValues);

      // ---------- Precedence + mixed operators ----------

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        1 || 0 && 0
      )", makeNumber(1), compareValues);          // == (1 || (0 && 0))

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        0 && 1 || 2
      )", makeNumber(2), compareValues);          // == ((0 && 1) || 2)

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        1 && 2 || 0 && 4
      )", makeNumber(2), compareValues);          // == ((1 && 2) || (0 && 4))

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        0 || 1 && 0 || 3
      )", makeNumber(3), compareValues);

      // ---------- With comparisons and if ----------

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl x = 2;
        decl y = 0;

        if (x == 2 && y == 0) {
          y = 10
        }

        y
      )", makeNumber(10), compareValues);

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl x = 2;
        decl y = 5;

        if (x == 2 || (y = 99)) {
          y = y + 1
        }

        y
      )", makeNumber(6), compareValues);          // the (y = 99) must be skipped

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl a = 0;
        decl b = 0;
        decl c = 0;

        if ((a = 1) && 0 || (b = 2)) {
          c = 3
        }

        array(a, b, c)
      )", make_arr({num(1), num(2), num(3)}), compareValues);          // a=1, b=2, c=3

      // ---------- Longer nested expression with side effects ----------

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl p = 0;
        decl q = 0;
        decl r = 0;
        decl s = 0;

        (1 && (p = 1) && 0) || (q = 2) || (r = 3) && (s = 4);

        array(p, q, r, s)
      )", make_arr({num(1), num(2), num(0), num(0)}), compareValues);          // p=1, q=2, r=0, s=0

      }

      TEST_BLOCK("While Loop OK") {

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          decl i = 0;

          while (i <= 10) {
            i = i + 1;
          }

          i
        )", makeNumber(11), compareValues);

        // While Loop Falls through
        TEST_DECL_PROGRAM_AND_COMPARE(R"(

          while (0) {
          }

        )", makeNull(), compareValues);

        TEST_BLOCK("JUMP_BACKWARDS Edge Case") {

          // While Loop if jump_to is zero #1
          TEST_DECL_PROGRAM_AND_COMPARE(R"(
            while (1) {
              break
            }
          )", makeNull(), compareValues);
          // While Loop if jump_to is zero #2
          TEST_DECL_PROGRAM_AND_COMPARE(R"(
            func func1() {
              while (1) {
                break
              }
            }
            func1()
          )", makeNull(), compareValues);
          // While Loop if jump_to is zero #3
          TEST_DECL_PROGRAM_AND_COMPARE(R"(
            decl l1 = lambda() {
              while(1) {
                break
              }
            }

            l1()
          )", makeNull(), compareValues);

        }


        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          decl i = 0;

          while (i < 10) {
            i = i + 1;
          }

          i
        )", makeNumber(10), compareValues);  

        // Nested While Loop
        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          decl i = 0;

          while (i <= 100) {
            decl ii = 0;
            while(ii <= 10) {
              ii = ii + 1
            }
            i = i + 1 + ii;
          }

          i
        )", makeNumber(108), compareValues);

      }


      TEST_BLOCK("While Loop Break") {
        // Simple break

        TEST_DECL_PROGRAM_AND_COMPARE(R"(

          decl i = 0;

          while(i < 10) {

            i = i + 1
            break
          }

          i
        )", makeNumber(1), compareValues);


// ---------- Basic nested while + break ----------

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl i = 0;
  decl j = 0;

  while (i < 5) {
    i = i + 1;
    while (j < 10) {
      j = j + 1;
      break
    }
  }

  array(i, j)
)", make_arr({num(5), num(5)}), compareValues);   // i=5, j=5

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl i = 0;
  decl j = 0;

  while (i < 3) {
    i = i + 1;
    j = 0;
    while (j < 5) {
      j = j + 1;
      if (j == 2) {
        break
      }
    }
  }

  array(i, j)
)", make_arr({num(3), num(2)}), compareValues);   // i=3, j=2 (inner always breaks at 2)

// ---------- break in outer vs inner ----------

// This is an edge case since the break MUST ensure to clean up the IF Block so that it can linearly proceed with END_WHILE_BLOCK
// See the "case InstructionOpCode::END_WHILE_BLOCK: {" statement block for more details
TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl a = 0;
  decl b = 0;

  while (a < 10) {
    a = a + 1;
    if(a == 1) {
      break
    }
  }

  a
)", makeNumber(1), compareValues);


TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl a = 0;
  decl b = 0;

  while (a < 10) {
    a = a + 1;
    while (b < 10) {
      b = b + 1;
      if (b == 3) {
        break
      }
    }
    if (a == 2) {
      break
    }
  }

  array(a, b)
)", make_arr({num(2), num(10)}), compareValues);   // a=2, b=10

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl x = 0;
  decl y = 0;
  decl z = 0;

  while (x < 4) {
    x = x + 1;
    y = 0;
    while (y < 4) {
      y = y + 1;
      z = z + 1;
      if (y == 2) {
        break
      }
    }
    if (x == 3) {
      break
    }
  }

  array(x, y, z)
)", make_arr({num(3), num(2), num(6)}), compareValues);   // x=3, y=2, z=6

// ---------- Logical conditions + short-circuit inside loops ----------

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl i = 0;
  decl side = 0;

  while (i < 5 && (side = side + 1)) {
    i = i + 1;
    if (i == 3 || 0) {
      break
    }
  }

  array(i, side)
)", make_arr({num(3), num(3)}), compareValues);   // i=3, side=3

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl n = 0;
  decl m = 0;

  while (n < 10) {
    n = n + 1;
    if (0 && (m = 99)) {
      break
    }
    if (n == 4 || (m = m + 1) && 0) {
      break
    }
  }

  array(n, m)
)", make_arr({num(4), num(3)}), compareValues);   // n=4, m=1 (the (m=m+1) runs once before the && 0)

// ---------- Deeper nesting ----------

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl a = 0;
  decl b = 0;
  decl c = 0;

  while (a < 3) {
    a = a + 1;
    b = 0;
    while (b < 3) {
      b = b + 1;
      c = 0;
      while (c < 3) {
        c = c + 1;
        if (c == 2) {
          break
        }
      }
      if (b == 2) {
        break
      }
    }
    if (a == 2) {
      break
    }
  }

  array(a, b, c)
)", make_arr({num(2), num(2), num(2)}), compareValues);   // a=2, b=2, c=2

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl total = 0;
  decl i = 0;

  while (i < 5) {
    i = i + 1;
    decl j = 0;
    while (j < 5) {
      j = j + 1;
      if (i == 2 && j == 3) {
        break
      }
      total = total + 1
    }
    if (i == 4) {
      break
    }
  }

  total
)", makeNumber(17), compareValues);  // outer runs 1..4, inner full for i=1,3 and partial for i=2

// ---------- break immediately / never / after side effects ----------

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl x = 0;

  while (1) {
    x = x + 1;
    break;
    x = x + 100
  }

  x
)", makeNumber(1), compareValues);

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl x = 0;
  decl y = 0;

  while (x < 3) {
    x = x + 1;
    while (1) {
      y = y + 1;
      break
    }
  }

  array(x, y)
)", make_arr({num(3), num(3)}), compareValues);   // y incremented once per outer iteration

      }


      TEST_BLOCK("While Loop Continue") {

        // Basic Continue OK
        TEST_DECL_PROGRAM_AND_COMPARE(R"(

          decl ii = 0
          decl i = 0;

          while(i < 10) {
            i = i + 1

            if(1) {
              continue
            }

            ii = 1
          }

          ii
        )", makeNumber(0), compareValues);

  // only the statements after continue are skipped, and only when it runs
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl sum = 0

    while (i < 10) {
      i = i + 1
      if (i == 3 || i == 7) {
        continue
      }
      sum = sum + i
    }

    array(i, sum)
  )", make_arr({num(10), num(45)}), compareValues);

  // continue on the last iteration still re-checks the condition and exits
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl checks = 0

    while ((checks = checks + 1) && i < 3) {
      i = i + 1
      continue
    }

    array(i, checks)
  )", make_arr({num(3), num(4)}), compareValues);

  // inner continue only affects the inner loop
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl inner = 0
    decl outer = 0

    while (i < 3) {
      i = i + 1
      decl j = 0
      while (j < 4) {
        j = j + 1
        if (j == 2) {
          continue
        }
        inner = inner + 1
      }
      outer = outer + 1
    }

    array(inner, outer)
  )", make_arr({num(9), num(3)}), compareValues);

  // outer continue after an inner loop has used break
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl hits = 0

    while (i < 5) {
      i = i + 1
      while (1) {
        break
      }
      if (i < 4) {
        continue
      }
      hits = hits + 1
    }

    array(i, hits)
  )", make_arr({num(5), num(2)}), compareValues);

  // continue out of nested ifs, with a decl in each scope
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl total = 0

    while (i < 100) {
      i = i + 1
      decl a = i
      if (1) {
        decl b = a
        if (1) {
          total = total + b
          continue
        }
      }
      total = 0
    }

    total
  )", makeNumber(5050), compareValues);

  // continue inside try must remove that try's handler
  TEST_DECL_PROGRAM_AND_COMPARE_THROW(R"(
    decl i = 0

    while (i < 3) {
      i = i + 1
      try {
        continue
      } catch(e) {
      }
    }

    throw 5
  )", makeNumber(5), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0

    while (i < 3) {
      i = i + 1
      try {
        continue
        i = 10
      } catch(e) {
      }
    }

    i
  )", makeNumber(3), compareValues);

  // continue inside catch
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl caught = 0
    decl normal = 0

    while (i < 6) {
      i = i + 1
      try {
        if (i == 2 || i == 5) {
          throw i
        }
      } catch(e) {
        caught = caught + e
        continue
      }
      normal = normal + 1
    }

    array(caught, normal)
  )", make_arr({num(7), num(4)}), compareValues);

  // continue inside a function, then return from the same loop
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func first_above(limit) {
      decl i = 0
      while (1) {
        i = i + 1
        if (i <= limit) {
          continue
        }
        return i
      }
    }

    array(first_above(3), 100 + first_above(5))
  )", make_arr({num(4), num(106)}), compareValues);

      }

    }


    TEST_BLOCK("Member/Attribute Access OK") {


      // Member Function Bind OK
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl arr = array()

        arr.push(1)

        arr
      )", make_arr({num(1)}), compareValues); 

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl arr = array()

        decl _push = arr.push

        _push(100)

        arr
      )", make_arr({num(100)}), compareValues); 

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl arr = array(2,)

        arr.push(1)
        arr.push(10)

        arr
      )", make_arr({num(2), num(1), num(10)}), compareValues); 

      // Built in Function Namespace can be accessed and called
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        sys.stdout(1, 3)
      )", makeNumber(0), compareValues); 

      // Unused member discarded via Pop_Top
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        sys.stdout
      )", obj_cast<ObjFunction* >(
          context->builtins.get_func("stdout").get_ptr()),
          compareValues); 


      // STORE MEMBERS
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl obj01 = namespace()

        obj01.a = 1

        obj01.a
      )", makeNumber(1), compareValues); 

      // Nested Store Members
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl obj01 = namespace()

        obj01.a = namespace()

        obj01.a.b = 10

        obj01.a.b
      )", makeNumber(10), compareValues); 

      // Chaining Store + Assignment Expression
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl c = 0;

        decl obj01 = namespace()

        obj01.a = namespace()

        obj01.c = obj01.a.b = c = 10

        array(c, obj01.c, obj01.a.b)
      )", make_arr({num(10), num(10), num(10)}), compareValues); 

      // Assignment Expression and Function Call
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        func func_a(a, b) {
          return a + b
        }

        decl c = 0;

        c = func_a(1, 5) && 4

        c
      )", makeNumber(4), compareValues); 

      // Store and Call Functions OK
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        func func1(a) {
          return a * 3
        }

        decl obj01 = namespace()

        obj01.func2 = func1

        obj01.func2(30)
      )", makeNumber(90), compareValues); 

      // Store Other Objects OK
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl obj01 = namespace()

        obj01.my_arr = array(0, 0)

        obj01.my_arr.push(100);

        obj01.my_arr
      )", make_arr({num(0), num(0), num(100)}), compareValues); 

    }
TEST_BLOCK("Member/Attribute Access — Nested & Edge Cases") {

  // Deeper nesting + overwrite
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl obj = namespace()
    obj.a = namespace()
    obj.a.b = namespace()
    obj.a.b.c = 1
    obj.a.b.c = 42
    obj.a.b.c
  )", makeNumber(42), compareValues);

  // Chain of stores that creates intermediate namespaces on the fly
  // (adjust if your language does not auto-vivify missing parents)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl obj = namespace()
    obj.x = namespace()
    obj.x.y = namespace()
    obj.x.y.z = 7
    array(obj.x.y.z, obj.x.y.z)
  )", make_arr({num(7), num(7)}), compareValues);

  // Store a namespace, then mutate it through two different paths
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl shared = namespace()
    shared.val = 1

    decl a = namespace()
    decl b = namespace()
    a.ref = shared
    b.ref = shared

    a.ref.val = 99
    array(a.ref.val, b.ref.val, shared.val)
  )", make_arr({num(99), num(99), num(99)}), compareValues);

  // Method stored on nested object + call
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func triple(n) { return n * 3 }

    decl outer = namespace()
    outer.inner = namespace()
    outer.inner.fn = triple

    outer.inner.fn(11)
  )", makeNumber(33), compareValues);

  // Re-bind a method after it has already been used
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func add1(n) { return n + 1 }
    func add10(n) { return n + 10 }

    decl obj = namespace()
    obj.op = add1
    decl first = obj.op(5)

    obj.op = add10
    decl second = obj.op(5)

    array(first, second)
  )", make_arr({num(6), num(15)}), compareValues);

  /*
  // TODO: Array of namespaces, mutate through index
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array()
    arr.push(namespace())
    arr.push(namespace())

    arr[0].x = 1
    arr[1].x = 2
    arr[0].x = arr[0].x + 10

    array(arr[0].x, arr[1].x)
  )", make_arr({num(11), num(2)}), compareValues);
  */

  // Nested store inside control flow
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl obj = namespace()
    obj.counter = 0

    decl i = 0
    while (i < 3) {
      i = i + 1
      obj.counter = obj.counter + i
      if (i == 2) {
        obj.early = 1
        break
      }
    }

    array(obj.counter, obj.early)
  )", make_arr({num(3), num(1)}), compareValues);

  // Function that closes over / mutates a namespace member
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl state = namespace()
    state.n = 0

    func inc() {
      state.n = state.n + 1
      return state.n
    }

    decl a = inc()
    decl b = inc()
    array(a, b, state.n)
  )", make_arr({num(1), num(2), num(2)}), compareValues);

  // Store the same function on multiple objects and call independently
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func id(x) { return x }

    decl a = namespace()
    decl b = namespace()
    a.f = id
    b.f = id

    array(a.f(10), b.f(20))
  )", make_arr({num(10), num(20)}), compareValues);

  // Chained assignment that also creates a nested namespace
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl root = namespace()
    decl tmp = 0

    root.a = namespace()
    root.a.b = root.a.c = tmp = 5

    array(tmp, root.a.b, root.a.c)
  )", make_arr({num(5), num(5), num(5)}), compareValues);

  // Access built-in, store it, then call the stored reference
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl f = sys.stdout
    f(42)
  )", makeNumber(0), compareValues); // result of the call (adjust expected value if stdout returns something else)

  // Edge: overwrite a primitive with a namespace and vice-versa
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl obj = namespace()
    obj.x = 1
    obj.x = namespace()
    obj.x.y = 2
    obj.x = 3

    obj.x
  )", makeNumber(3), compareValues);
}


    TEST_BLOCK("Exceptions Try and Catch") {
      // No Exceptions Thrown OK
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl c = 0

        try {
          c = 1
        } catch(e) {
          c = 2
        }

        c
      )", makeNumber(1), compareValues);

      // No Exceptions Thrown OK
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        func func1(a, b) {
          return a + b
        }
        decl c = 0

        try {
          c = func1(1, 2)
        } catch(e) {
          c = 2
        }

        c
      )", makeNumber(3), compareValues);

      // TRY_NO_THROW_JUMP after jumping to the end of the bytecode buffer
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        try {
        } catch(e) {
        }
      )", Null(), compareValues);
      

      // Top level of the program throws
      TEST_DECL_PROGRAM_AND_COMPARE_THROW(R"(
        throw 77;
      )", makeNumber(77), compareValues);

      // Top level of the program throws an expression
      TEST_DECL_PROGRAM_AND_COMPARE_THROW(R"(
        throw 77 + 23;
      )", makeNumber(100), compareValues);

      // Unreachable code OK after the throw
      TEST_DECL_PROGRAM_AND_COMPARE_THROW(R"(
        throw 22;

        array(1, 2)
      )", makeNumber(22), compareValues);

      // Unreachable code OK after the throw
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl c = 2
        func func_throw() {
          throw 22;
        }

        try {
          array(func_throw(), c = 10)
        } catch(e) {
        }

        c
      )", makeNumber(2), compareValues);

      // Function throws
      TEST_DECL_PROGRAM_AND_COMPARE_THROW(R"(
        func func1(a) {
          if(a == 2) {
            throw a
          }
          return 1
        }

        func1(2)
      )", makeNumber(2), compareValues);


      // Recursion throw
      TEST_DECL_PROGRAM_AND_COMPARE_THROW(R"(

        func func1(a) {
          if(a == 10) {
            throw 10 + 100
          }
          return func1(a+1) + 1
        }

        func1(0)
      )", makeNumber(110), compareValues);

      // Exception Caught
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl c = 0

        try {
          throw 22
          c = 1
        } catch(e) {
          c = e
        }

        c
      )", makeNumber(22), compareValues);

    }
TEST_BLOCK("Exceptions | Nested & Edge Cases") {

  // Rethrows
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = 0
    decl b = 0

    try {
      try {
        throw 11
        a = 10
      } catch(e) {
        throw e
      }
    } catch(e) {
      b = e
    }

    array(a, b)
  )", make_arr({num(0), num(11)}), compareValues);

  // Nested try: inner catch handles it, outer is not entered
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = 0
    decl b = 0

    try {
      try {
        throw 10
        a = 1
      } catch(e) {
        a = e
      }
      b = 2
    } catch(e) {
      b = 99
    }

    array(a, b)
  )", make_arr({num(10), num(2)}), compareValues);

  // Nested try: inner does not catch, outer does
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = 0
    decl b = 0

    try {
      try {
        throw 20
      } catch(e) {
        throw e 
      }
      b = 2
    } catch(e) {
      a = e
      b = 3
    }

    array(a, b)
  )", make_arr({num(20), num(3)}), compareValues);

  // Rethrow from catch, caught by outer
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl result = 0

    try {
      try {
        throw 5
      } catch(e) {
        throw e + 1
      }
    } catch(e) {
      result = e
    }

    result
  )", makeNumber(6), compareValues);

  // Throw inside catch (new exception replaces the old one)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl result = 0

    try {
      try {
        throw 1
      } catch(e) {
        throw 100
      }
    } catch(e) {
      result = e
    }

    result
  )", makeNumber(100), compareValues);

  // Function throws, caught by caller
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func may_throw(x) {
      if (5 < x) {
        throw x * 2
      }
      return x
    }

    decl a = 0
    decl b = 0

    try {
      a = may_throw(3)
      b = may_throw(10)
      a = 99
    } catch(e) {
      b = e
    }

    array(a, b)
  )", make_arr({num(3), num(20)}), compareValues);

  // Recursive calls: throw unwinds several frames, then is caught
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func rec(n) {
      if (n == 4) {
        throw n * 10
      }
      return rec(n + 1) + 1
    }

    decl result = 0
    try {
      result = rec(0)
    } catch(e) {
      result = e
    }

    result
  )", makeNumber(40), compareValues);

  // try/catch inside a loop — some iterations throw, loop continues
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl sum = 0
    decl caught = 0

    while (i < 5) {
      i = i + 1
      try {
        if (i == 2 || i == 4) {
          throw i
        }
        sum = sum + i
      } catch(e) {
        caught = caught + 1
        sum = sum + e
      }
    }

    array(sum, caught)
  )", make_arr({num(15), num(2)}), compareValues);  // 1+2+3+4+5 = 15, two catches

  // Exception value is itself an expression with side effects
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 0

    try {
      throw (x = 7) + 3
    } catch(e) {
    }

    array(x)
  )", make_arr({num(7)}), compareValues); // x should already be 7

  // More precise version of the above
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 0
    decl thrown = 0

    try {
      throw (x = 7) + 3
    } catch(e) {
      thrown = e
    }

    array(x, thrown)
  )", make_arr({num(7), num(10)}), compareValues);

  // Catch, then continue and throw a different exception later
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    try {
      try {
        throw 1
      } catch(e) {
        log.push(e)
      }
      throw 2
    } catch(e) {
      log.push(e)
    }

    log
  )", make_arr({num(1), num(2)}), compareValues);

  // Empty catch still swallows the exception
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl reached = 0

    try {
      throw 42
    } catch(e) {
    }

    reached = 1
    reached
  )", makeNumber(1), compareValues);

  // Throw from inside a nested function called from try
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func inner() {
      throw 77
    }

    func outer() {
      inner()
      return 1
    }

    decl result = 0
    try {
      result = outer()
    } catch(e) {
      result = e
    }

    result
  )", makeNumber(77), compareValues);

  // throw exits a single while, caught outside
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl sum = 0
    decl caught = 0

    try {
      while (i < 10) {
        i = i + 1
        sum = sum + i
        if (i == 4) {
          throw 100
        }
      }
      sum = 999
    } catch(e) {
      caught = e
    }

    array(i, sum, caught)
  )", make_arr({num(4), num(10), num(100)}), compareValues);

  // throw exits nested whiles, caught by outer try
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = 0
    decl b = 0
    decl result = 0

    try {
      while (a < 5) {
        a = a + 1
        b = 0
        while (b < 5) {
          b = b + 1
          if (a == 2 && b == 3) {
            throw 42
          }
        }
      }
    } catch(e) {
      result = e
    }

    array(a, b, result)
  )", make_arr({num(2), num(3), num(42)}), compareValues);

  // try/catch *inside* the loop — throw is caught, loop continues
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl good = 0
    decl bad = 0

    while (i < 6) {
      i = i + 1
      try {
        if (i == 2 || i == 5) {
          throw i
        }
        good = good + 1
      } catch(e) {
        bad = bad + 1
      }
    }

    array(i, good, bad)
  )", make_arr({num(6), num(4), num(2)}), compareValues);

  // throw inside inner try, not caught by it, exits loop and is caught outside
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl inner_caught = 0
    decl outer_caught = 0

    try {
      while (i < 10) {
        i = i + 1
        try {
          if (i == 3) {
            throw 30
          }
        } catch(e) {
          if (e == 99) {
            inner_caught = 1
          }
          throw e 
        }
      }
    } catch(e) {
      outer_caught = e
    }

    array(i, inner_caught, outer_caught)
  )", make_arr({num(3), num(0), num(30)}), compareValues);

  // break vs throw in the same loop
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl mode = 0

    try {
      while (i < 10) {
        i = i + 1
        if (i == 3) {
          break
        }
        if (i == 7) { 
          throw 70
        }
      }
      mode = 1
    } catch(e) {
      mode = 2
    }

    array(i, mode)
  )", make_arr({num(3), num(1)}), compareValues);

  // opposite: throw happens before any break
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl mode = 0

    try {
      while (i < 10) {
        i = i + 1
        if (i == 4) {
          throw 40
        }
        if (i == 6) {
          break
        }
      }
      mode = 1
    } catch(e) {
      mode = e
    }

    array(i, mode)
  )", make_arr({num(4), num(40)}), compareValues);

  // Nested loops + throw from deepest level + side-effect counters
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 0
    decl y = 0
    decl z = 0
    decl thrown = 0

    try {
      while (x < 4) {
        x = x + 1
        y = 0
        while (y < 4) {
          y = y + 1
          z = z + 1
          if (x == 2 && y == 2) {
            throw 99
          }
        }
      }
    } catch(e) {
      thrown = e
    }

    array(x, y, z, thrown)
  )", make_arr({num(2), num(2), num(6), num(99)}), compareValues);

TEST_BLOCK("Jumps out of try / loops") {

  // Break inside try must remove that try's handler
  TEST_DECL_PROGRAM_AND_COMPARE_THROW(R"(
    while (1) {
      try {
        break
      } catch(e) {
      }
    }
    throw 5
  )", makeNumber(5), compareValues);

  // Return inside try must remove that try's handler
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f() {
      try {
        return 1
      } catch(e) {
        return 2
      }
    }

    decl r = 0
    try {
      f()
      throw 9
    } catch(e) {
      r = e
    }
    r
  )", makeNumber(9), compareValues);

  // Return from nested loops, called repeatedly inside an expression
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f(x) {
      while (1) {
        while (1) {
          if (1) {
            return x
          }
        }
      }
    }

    array(f(1) + f(2), f(3))
  )", make_arr({num(3), num(3)}), compareValues);


  // Throws within the conditions of the if/while statements
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func throws(x) {
      throw x
    }

    decl i = 0

    try {

      while(throws(1)) {
        i = 10 // Unreachable
      }
      
      i = 11 // Unreachable

    } catch(e) {
      i = e
    }

    i

  )", num(1), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func throws(x) {
      throw x
    }

    decl i = 0

    try {

      if(throws(1)) {
        i = 10 // Unreachable
      }
      
      i = 11 // Unreachable

    } catch(e) {
      i = e
    }

    i

  )", num(1), compareValues);

}

TEST_BLOCK("Throw / Unwind") {

  // 1. throw and catch in the same frame; code after the throw never runs
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    try {
      log.push(1)
      throw 5
      log.push(2)
    } catch (e) {
      log.push(e)
    }

    log.push(3)
    log
  )", make_arr({num(1), num(5), num(3)}), compareValues);

  // 2. thrown from a function, caught by the caller
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func thrower() {
      throw "boom"
    }

    decl r = 0

    try {
      thrower()
    } catch (e) {
      r = e
    }

    r
  )", make_str("boom"), compareValues);

  // 3. three frames deep; nothing after the call runs in any frame
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func c() {
      log.push("c")
      throw 7
      log.push("c2")
    }

    func b() {
      log.push("b")
      c()
      log.push("b2")
    }

    func a() {
      log.push("a")
      b()
      log.push("a2")
    }

    decl r = 0

    try {
      a()
    } catch (e) {
      r = e
    }

    log.push("done")
    array(r, log)
  )", make_arr({num(7), make_arr({make_str("a"), make_str("b"), make_str("c"), make_str("done")})}), compareValues);

  // 4. the middle function catches; the outer try is never reached and the middle function keeps running
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func c() {
      throw 1
    }

    func b() {
      decl r = 0

      try {
        c()
      } catch (e) {
        r = e + 10
      }

      return r + 100
    }

    func a() {
      decl r = 0

      try {
        r = b()
      } catch (e) {
        r = 999
      }

      return r
    }

    a()
  )", makeNumber(111), compareValues);

  // 5. a try at every depth: the nearest one wins
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func d3() {
      try {
        throw 3
      } catch (e) {
        log.push(e)
      }
    }

    func d2() {
      try {
        d3()
        log.push("d2")
      } catch (e) {
        log.push(e + 20)
      }
    }

    func d1() {
      try {
        d2()
      } catch (e) {
        log.push(e + 10)
      }
    }

    d1()
    log
  )", make_arr({num(3), make_str("d2")}), compareValues);

  // 6. the same, but the innermost function has no try: the next one up catches
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func d3() {
      throw 3
    }

    func d2() {
      try {
        d3()
        log.push("d2")
      } catch (e) {
        log.push(e + 20)
      }
      log.push("d2 after")
    }

    func d1() {
      try {
        d2()
        log.push("d1")
      } catch (e) {
        log.push(e + 10)
      }
    }

    d1()
    log
  )", make_arr({num(23), make_str("d2 after"), make_str("d1")}), compareValues);

  // 7. a catch rethrows a changed value to an outer function
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func inner() {
      throw 1
    }

    func mid() {
      try {
        inner()
      } catch (e) {
        throw e + 1
      }
    }

    decl r = 0

    try {
      mid()
    } catch (e) {
      r = e
    }

    r
  )", makeNumber(2), compareValues);

  // 8. a throw from a catch is caught by the enclosing try in the same frame
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    try {
      try {
        throw 1
      } catch (e) {
        log.push(e)
        throw 2
      }
      log.push("unreached")
    } catch (f) {
      log.push(f)
    }

    log.push("after")
    log
  )", make_arr({num(1), num(2), make_str("after")}), compareValues);

  // 9. a try inside a catch
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl r = 0

    try {
      throw 1
    } catch (e) {
      try {
        throw e + 1
      } catch (f) {
        r = f + 10
      }
    }

    r
  )", makeNumber(12), compareValues);

  // 10. return from inside try and catch; the functions stay usable afterwards
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f() {
      try {
        return 1
      } catch (e) {
        return 2
      }
      return 3
    }

    func g() {
      try {
        throw 0
      } catch (e) {
        return 5
      }
      return 6
    }

    func h() {
      try {
        try {
          throw 0
        } catch (e) {
          return 7
        }
      } catch (e) {
        return 8
      }
    }

    array(f(), g(), h(), f(), g(), h())
  )", make_arr({num(1), num(5), num(7), num(1), num(5), num(7)}), compareValues);

  // 11. break out of a try, from inside an if
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()
    decl i = 0

    while (i < 10) {
      try {
        if (i == 3) {
          break
        }
        log.push(i)
      } catch (e) {
        log.push("x")
      }
      i = i + 1
    }

    log.push(i)
    log
  )", make_arr({num(0), num(1), num(2), num(3)}), compareValues);

  // 12. continue out of a try and out of a catch
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()
    decl i = 0

    while (i < 6) {
      i = i + 1
      try {
        if (i == 2) {
          continue
        }
        if (i == 4) {
          throw i
        }
        log.push(i)
      } catch (e) {
        if (e == 4) {
          continue
        }
        log.push(100)
      }
      log.push(i * 10)
    }

    log
  )", make_arr({num(1), num(10), num(3), num(30), num(5), num(50), num(6), num(60)}), compareValues);

  // 13. a try per iteration, some iterations throw mid-expression
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = lambda(n) {
      if (n == 2) {
        throw 200
      }
      if (n == 5) {
        throw 500
      }
      return n
    }

    decl i = 0
    decl sum = 0
    decl caught = array()

    while (i < 8) {
      try {
        sum = sum + t(i)
      } catch (e) {
        caught.push(e)
      }
      i = i + 1
    }

    array(sum, caught)
  )", make_arr({num(21), make_arr({num(200), num(500)})}), compareValues);

  // 14. a throw inside a while inside a function; the function is reusable afterwards
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func scan(limit, bad) {
      decl i = 0
      while (i < limit) {
        if (i == bad) {
          throw i
        }
        i = i + 1
      }
      return i
    }

    decl r = array()

    try {
      scan(10, 4)
    } catch (e) {
      r.push(e)
    }

    r.push(scan(3, 9))

    try {
      scan(5, 0)
    } catch (e) {
      r.push(e)
    }

    r.push(scan(2, 9))
    r
  )", make_arr({num(4), num(3), num(0), num(2)}), compareValues);

  // 15. temporaries on the stack: nested arithmetic, call arguments and a ternary
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl t = lambda(v) {
      log.push(v)
      return v
    }

    func boom() {
      throw "x"
    }

    decl r = array()

    try {
      r.push(1 + (2 * (t(3) + boom())))
    } catch (e) {
      r.push(e)
    }

    try {
      r.push(array(t(1), t(2), boom(), t(4)))
    } catch (e) {
      r.push(e)
    }

    try {
      r.push(t(1) ? boom() : 9)
    } catch (e) {
      r.push(e)
    }

    array(r, log)
  )", make_arr({make_arr({make_str("x"), make_str("x"), make_str("x")}), make_arr({num(3), num(1), num(2), num(1)})}), compareValues);

  // 16. a thrown array is the same array in the catch
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl payload = array(1)

    try {
      throw payload
    } catch (e) {
      e.push(2)
    }

    payload
  )", make_arr({num(1), num(2)}), compareValues);

  // 17. the catch parameter shadows an outer variable and does not leak out
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl e = 100
    decl r = array()

    try {
      throw 1
    } catch (e) {
      e = 5
      r.push(e)
    }

    r.push(e)
    r
  )", make_arr({num(5), num(100)}), compareValues);

  // 18. a throw through two lambdas; state written before the throw stays
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl inner = lambda(v) {
      log.push(v)
      throw v + 1
    }

    decl outer = lambda(v) {
      log.push(v)
      inner(v + 1)
      log.push("unreached")
    }

    decl r = 0

    try {
      outer(1)
    } catch (e) {
      r = e
    }

    array(r, log)
  )", make_arr({num(3), make_arr({num(1), num(2)})}), compareValues);

  // 19. a lambda that catches what the lambda it was given throws
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl safe = lambda(f) {
      try {
        return f()
      } catch (e) {
        return e
      }
    }

    decl ok = lambda() {
      return 1
    }

    decl bad = lambda() {
      throw 2
    }


    array(safe(ok), safe(bad), safe(ok), safe(bad))
  )", make_arr({num(1), num(2), num(1), num(2)}), compareValues);



  // The Lambda must still capture the catch block parameter
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array()

    decl safe = lambda(f) {
      try {
        return f()
      } catch (e) {
        arr.push(
          lambda() {
            return e
        })

      }
    }

    decl bad = lambda() {
      throw 2
    }

    safe(bad)

    arr[0]()
  )", makeNumber(2), compareValues);

  // 22. a try that does not throw skips its catch and keeps the function going
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func f(x) {
      try {
        log.push(x)
      } catch (e) {
        log.push("c")
      }
      return x + 1
    }

    array(f(1), f(2), log)
  )", make_arr({num(2), num(3), make_arr({num(1), num(2)})}), compareValues);

  // 23. break inside a try in the inner loop only leaves the inner loop
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()
    decl i = 0

    while (i < 3) {
      decl j = 0
      while (j < 3) {
        try {
          if (j == 1) {
            break
          }
          log.push(i * 10 + j)
        } catch (e) {
          log.push("x")
        }
        j = j + 1
      }
      i = i + 1
    }

    log
  )", make_arr({num(0), num(10), num(20)}), compareValues);

  // 24. a throw from an if inside a while inside a try; later loops still work
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl log = array()

    try {
      while (i < 5) {
        if (i == 2) {
          throw i
        }
        log.push(i)
        i = i + 1
      }
    } catch (e) {
      log.push("c")
    }

    log.push("after")

    while (i < 4) {
      log.push(i)
      i = i + 1
    }

    array(log, i)
  )", make_arr({make_arr({num(0), num(1), make_str("c"), make_str("after"), num(2), num(3)}), num(4)}), compareValues);

  // 25. a thousand throws and catches in a loop (scope and frame leaks show up here)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func boom(n) {
      throw n
    }

    decl count = 0
    decl i = 0

    while (i < 1000) {
      try {
        boom(i)
      } catch (e) {
        count = count + e
      }
      i = i + 1
    }

    count
  )", makeNumber(499500), compareValues);

  // 26. a function that throws from its own catch can be called again
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f(n) {
      try {
        throw n
      } catch (e) {
        throw e + 10
      }
    }

    decl r = array()

    try {
      f(1)
    } catch (e) {
      r.push(e)
    }

    try {
      f(2)
    } catch (e) {
      r.push(e)
    }

    r
  )", make_arr({num(11), num(12)}), compareValues);

  // 27. a caught throw inside an expression of an outer call that keeps going
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func safe_div(a, b) {
      try {
        if (b == 0) {
          throw "div"
        }
        return a * b
      } catch (e) {
        return 0
      }
    }

    array(1 + safe_div(2, 3), 10 + safe_div(5, 0), safe_div(1, 0) + safe_div(2, 2))
  )", make_arr({num(7), num(10), num(4)}), compareValues);

}

TEST_BLOCK("Frames and operators") {

  // Parameters survive two recursive calls
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func fib(n) {
      if (n < 2) {
        return n
      }
      return fib(n - 1) + fib(n - 2)
    }

    fib(10)
  )", makeNumber(55), compareValues);

  // Subtraction is left associative
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    10 - 4 - 3
  )", makeNumber(3), compareValues);

  // Chained store: targets are evaluated left to right
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()
    decl a = array(0)
    decl b = array(0)

    func pick(arr, tag) {
      log.push(tag)
      return arr
    }

    pick(a, 1)[0] = pick(b, 2)[0] = 5

    array(log[0], log[1], a[0], b[0])
  )", make_arr({num(1), num(2), num(5), num(5)}), compareValues);
}

}

  TEST_BLOCK("Built-in Function that throws | OK") {

    TEST_DECL_PROGRAM_AND_COMPARE_THROW(R"(
      
      function_that_throws(1, 2);

    )", make_str("This function cannot accept more than 1 argument."), compareValues);


    // Member Function throws and it is caught
    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      decl arr = array()

      decl err = 0

      try {
        arr.push()
      }
      catch(e) {
       err = e
      }

      array(arr.size(), err)
    )", make_arr({ num(0), make_str("The push function at least takes 1 argument.") }), compareValues);

    // Zero arguments -> returns 0
    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      function_that_throws()
    )", makeNumber(0), compareValues);

    // One argument -> returns 0
    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      function_that_throws(42)
    )", makeNumber(0), compareValues);

    // Catching too-many-args case
    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      decl msg = 0
      try {
        function_that_throws(1, 2, 3)
      } catch(e) {
        msg = e
      }
      msg
    )", make_str("This function cannot accept more than 1 argument."), compareValues);

    // Throw from inside a user function, caught by caller
    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      func wrapper(a, b) {
        return function_that_throws(a, b)
      }

      decl result = 0
      try {
        result = wrapper(10, 20)
      } catch(e) {
        result = e
      }
      result
    )", make_str("This function cannot accept more than 1 argument."), compareValues);

    // Inside a loop - first bad call throws and exits
    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      decl i = 0
      decl caught = 0

      try {
        while (i < 5) {
          i = i + 1
          if (i == 3) {
            function_that_throws(i, i)
          }
        }
      } catch(e) {
        caught = e
      }

      array(i, caught)
    )", make_arr({num(3), make_str("This function cannot accept more than 1 argument.")}), compareValues);

    // Nested try: inner catch rethrows, outer catches the string
    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      decl final = 0

      try {
        try {
          function_that_throws(1, 2)
        } catch(e) {
          throw e
        }
      } catch(e) {
        final = e
      }

      final
    )", make_str("This function cannot accept more than 1 argument."), compareValues);

    // Multiple calls - good call returns 0, bad call is caught
    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      decl a = function_that_throws(1)
      decl b = 0

      try {
        function_that_throws(1, 2)
      } catch(e) {
        b = e
      }

      array(a, b)
    )", make_arr({num(0), make_str("This function cannot accept more than 1 argument.")}), compareValues);

  }


    TEST_BLOCK("Subscript Access/Store") {

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl arr = array()

        arr.push(1)
        arr.push(10)

        array(arr[0], arr[1])
      )", make_arr({num(1), num(10)}), compareValues);

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl arr = array()

        arr.push(111)

        decl c = arr[0]

        c
      )", makeNumber(111), compareValues);

      // Store Subscript evaluates to the value stored/assigned
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl arr = array()

        arr.push(111)


        arr[0] = 12
      )", makeNumber(12), compareValues);

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl arr = array()

        arr.push(1)
        arr.push(10)

        arr[0] = 11
        arr[1] = 12

        array(arr[0], arr[1])
      )", make_arr({num(11), num(12)}), compareValues);

    }


TEST_BLOCK("Subscript Access/Store — Complex & Edge Cases") {

  // Side-effecting index expression on the left
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0, 0, 0)
    decl b = 0

    arr[b = 1] = 3

    array(arr[0], arr[1], arr[2], b)
  )", make_arr({num(0), num(3), num(0), num(1)}), compareValues);

  // Side-effecting index + chained assignment #1
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0, 0, 0)
    decl b = 0
    decl c = 0

    arr[b = 1] = c = 3

    array(arr[0], arr[1], arr[2], b, c)
  )", make_arr({num(0), num(3), num(0), num(1), num(3)}), compareValues);

  // Side-effecting index + chained assignment #2
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0, 0, 0)
    decl b = 0
    decl c = 0

    c = arr[b = 1] = 3

    array(arr[0], arr[1], arr[2], b, c)
  )", make_arr({num(0), num(3), num(0), num(1), num(3)}), compareValues);

  // Nested side effects in index
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(10, 20, 30, 40)
    decl i = 0
    decl j = 0

    arr[i = j = 2] = 99

    array(arr[2], i, j)
  )", make_arr({num(99), num(2), num(2)}), compareValues);

  // Store a function in an array and call it via subscript
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func double(n) { return n * 2 }

    decl arr = array()
    arr.push(double)

    arr[0](21)
  )", makeNumber(42), compareValues);

  // Array of namespaces — subscript then member
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array()
    arr.push(namespace())
    arr.push(namespace())

    arr[0].x = 5
    arr[1].x = 7
    arr[0].x = arr[0].x + 1

    array(arr[0].x, arr[1].x)
  )", make_arr({num(6), num(7)}), compareValues);

  // a[0].d.push(1) style — intermediate values preserved
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array()
    arr.push(namespace())
    arr[0].d = array()

    arr[0].d.push(1)
    arr[0].d.push(2)

    arr[0].d
  )", make_arr({num(1), num(2)}), compareValues);

  // Reference Counting | intermediate Objects preserved
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func mutate_member(obj, v) {
      obj.arr.push(v)
      return 0
    }

    decl obj = namespace()

    obj.arr = array()

    mutate_member(obj, 3)

    obj.arr
  )", make_arr({ num(3) }), compareValues);

  // Reference Counting | Objects preserved via Subscript
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0)

    decl arr1 = array(0)

    arr[0] = arr1

    arr[0][0] = 40


    arr
  )", make_arr({ make_arr({ num(40) }) }), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0)

    decl arr1 = array(0)

    arr[0] = arr1

    decl b = 1
    decl c = 1; // Semi-Colon needed here :)

    (b && c) && (((b = arr)[0])[0] = 33)



    arr[0]
  )", make_arr({ num(33) }), compareValues);

  // Deeper chain: subscript -> member -> subscript
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl outer = array()
    outer.push(namespace())
    outer[0].inner = array(0, 0)

    outer[0].inner[1] = 42

    outer[0].inner[1]
  )", makeNumber(42), compareValues);

  // Subscript used as both index source and target in a loop
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(1, 2, 3, 4)
    decl i = 0

    while (i < 3) {
      arr[i] = arr[i + 1]
      i = i + 1
    }

    array(arr[0], arr[1], arr[2], arr[3])
  )", make_arr({num(2), num(3), num(4), num(4)}), compareValues);

  // Multiple subscript stores with the same side-effecting index expression
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0, 0, 0, 0)
    decl k = 0

    arr[k = 1] = 10
    arr[k = 1] = 20
    arr[k = 2] = 30

    array(arr[1], arr[2], k)
  )", make_arr({num(20), num(30), num(2)}), compareValues);

  // Function stored in nested structure and called
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func add(a, b) { return a + b }

    decl arr = array()
    arr.push(namespace())
    arr[0].fn = add

    arr[0].fn(10, 32)
  )", makeNumber(42), compareValues);

  // Chained subscript assignment
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = array(0, 0)
    decl b = array(0, 0)

    a[0] = b[1] = 5

    array(a[0], b[1])
  )", make_arr({num(5), num(5)}), compareValues);

  // Evaluation Order OK
TEST_BLOCK("Subscript Evaluation Order / Precedence") {

  // Multiple side effects in the index (left-to-right)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0, 0, 0, 0)
    decl a = 0
    decl b = 0

    arr[(a = 1) + (b = 2)] = 42

    array(arr[3], a, b)
  )", make_arr({num(42), num(1), num(2)}), compareValues);

  // RHS is evaluated after the index
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(10, 20)
    decl i = 0

    arr[i = 0] = arr[i = 1]

    array(arr[0], arr[1], i)
  )", make_arr({num(20), num(20), num(1)}), compareValues);

  // Nested subscript on the RHS — full RHS finishes before the store
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl src = array(7, 8, 9)
    decl dst = array(0, 0, 0)
    decl i = 0

    dst[i = 1] = src[i = 2]

    array(dst[1], i)
  )", make_arr({num(9), num(2)}), compareValues);

  // Chained assignment: rightmost value is computed first, then stores happen left-to-right? 
  // (or right-to-left — this test locks down whatever your language actually does)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = array(0, 0)
    decl b = array(0, 0)
    decl c = 0

    a[0] = b[1] = (c = 5)

    array(a[0], b[1], c)
  )", make_arr({num(5), num(5), num(5)}), compareValues);

  // Side effects in both index and value of a chained store
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0, 0, 0)
    decl x = 0
    decl y = 0

    arr[x = 1] = arr[y = 2] = 77

    array(arr[1], arr[2], x, y)
  )", make_arr({num(77), num(77), num(1), num(2)}), compareValues);

  // Get inside index expression
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(2, 0, 0)
    decl i = 0

    arr[arr[i = 0]] = 55

    array(arr[2], i)
  )", make_arr({num(55), num(0)}), compareValues);

  // Function call in the index — call happens before the store
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0, 0, 0)
    decl called = 0

    func idx() {
      called = 1
      return 2
    }

    arr[idx()] = 123

    array(arr[2], called)
  )", make_arr({num(123), num(1)}), compareValues);

  // Subscript get used as an index for another get
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(1, 2, 3, 4)

    arr[arr[1]]
  )", makeNumber(3), compareValues);   // arr[2] → 3

  // Store whose RHS itself does a store (order must be well-defined)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = array(0, 0)
    decl b = array(0, 0)

    a[0] = (b[1] = 9)

    array(a[0], b[1])
  )", make_arr({num(9), num(9)}), compareValues);
}

}


TEST_BLOCK("Reference Counting OK") {

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array()

    decl i = 0

    while(i < 3) {
      decl arr1 = arr

      arr1.push(i)

      i = i + 1
    }

    arr
  )", make_arr({num(0), num(1), num(2)}), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array()

    decl i = 0

    while(i < 3) {
      decl arr1 = arr

      arr1.push(i)

      if(i == 2) {
        decl arr2 = arr1
        arr2.push(22)
      }

      i = i + 1
    }

    arr.push(33)

    arr
  )", make_arr({num(0), num(1), num(2), num(22), num(33)}), compareValues);

  // Referencing Counting | Self reference assignment
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(1, 2, 3)

    decl arr1 = arr

    arr = arr1

    arr1.push(4)

    arr
  )", make_arr({num(1), num(2), num(3), num(4)}), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(1, 2, 3)

    decl arr1 = (arr = arr)

    arr = arr1

    arr1.push(4)

    arr
  )", make_arr({num(1), num(2), num(3), num(4)}), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(1, 2, 3)

    decl arr1 = (arr = arr)

    arr1.push(4)

    arr
  )", make_arr({num(1), num(2), num(3), num(4)}), compareValues);


  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(1, 2, 3)

    decl arr1 = arr;

    (arr = arr1).push(5)

    arr
  )", make_arr({num(1), num(2), num(3), num(5)}), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(1, 2, 3)

    arr = arr

    arr
  )", make_arr({num(1), num(2), num(3)}), compareValues);

  // String Copy | Referencing Counting | Self reference assignment
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl str = "my_str"

    str
  )", make_str("my_str"), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl str = "my_str"

    str = str

    str
  )", make_str("my_str"), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl str = "my_str"

    decl str1 = (str = str)

    array(str, str1)
  )", make_arr({ make_str("my_str"), make_str("my_str") }), compareValues);

}


TEST_BLOCK("Short-circuit | All Truth Combinations") {

  // a && b && c
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl out = array()

    func t(id, v) {
      out.push(id)
      return v
    }

    out.push(t(1, 0) && t(2, 0) && t(3, 0))
    out.push(t(1, 11) && t(2, 0) && t(3, 0))
    out.push(t(1, 0) && t(2, 12) && t(3, 0))
    out.push(t(1, 11) && t(2, 12) && t(3, 0))
    out.push(t(1, 0) && t(2, 0) && t(3, 13))
    out.push(t(1, 11) && t(2, 0) && t(3, 13))
    out.push(t(1, 0) && t(2, 12) && t(3, 13))
    out.push(t(1, 11) && t(2, 12) && t(3, 13))

    out
  )", make_arr({num(1), num(0), num(1), num(2), num(0), num(1), num(0), num(1), num(2), num(3), num(0), num(1), num(0), num(1), num(2), num(0), num(1), num(0), num(1), num(2), num(3), num(13)}), compareValues);

  // a || b || c
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl out = array()

    func t(id, v) {
      out.push(id)
      return v
    }

    out.push(t(1, 0) || t(2, 0) || t(3, 0))
    out.push(t(1, 11) || t(2, 0) || t(3, 0))
    out.push(t(1, 0) || t(2, 12) || t(3, 0))
    out.push(t(1, 11) || t(2, 12) || t(3, 0))
    out.push(t(1, 0) || t(2, 0) || t(3, 13))
    out.push(t(1, 11) || t(2, 0) || t(3, 13))
    out.push(t(1, 0) || t(2, 12) || t(3, 13))
    out.push(t(1, 11) || t(2, 12) || t(3, 13))

    out
  )", make_arr({num(1), num(2), num(3), num(0), num(1), num(11), num(1), num(2), num(12), num(1), num(11), num(1), num(2), num(3), num(13), num(1), num(11), num(1), num(2), num(12), num(1), num(11)}), compareValues);

  // a && b || c
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl out = array()

    func t(id, v) {
      out.push(id)
      return v
    }

    out.push(t(1, 0) && t(2, 0) || t(3, 0))
    out.push(t(1, 11) && t(2, 0) || t(3, 0))
    out.push(t(1, 0) && t(2, 12) || t(3, 0))
    out.push(t(1, 11) && t(2, 12) || t(3, 0))
    out.push(t(1, 0) && t(2, 0) || t(3, 13))
    out.push(t(1, 11) && t(2, 0) || t(3, 13))
    out.push(t(1, 0) && t(2, 12) || t(3, 13))
    out.push(t(1, 11) && t(2, 12) || t(3, 13))

    out
  )", make_arr({num(1), num(3), num(0), num(1), num(2), num(3), num(0), num(1), num(3), num(0), num(1), num(2), num(12), num(1), num(3), num(13), num(1), num(2), num(3), num(13), num(1), num(3), num(13), num(1), num(2), num(12)}), compareValues);

  // a || b && c
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl out = array()

    func t(id, v) {
      out.push(id)
      return v
    }

    out.push(t(1, 0) || t(2, 0) && t(3, 0))
    out.push(t(1, 11) || t(2, 0) && t(3, 0))
    out.push(t(1, 0) || t(2, 12) && t(3, 0))
    out.push(t(1, 11) || t(2, 12) && t(3, 0))
    out.push(t(1, 0) || t(2, 0) && t(3, 13))
    out.push(t(1, 11) || t(2, 0) && t(3, 13))
    out.push(t(1, 0) || t(2, 12) && t(3, 13))
    out.push(t(1, 11) || t(2, 12) && t(3, 13))

    out
  )", make_arr({num(1), num(2), num(0), num(1), num(11), num(1), num(2), num(3), num(0), num(1), num(11), num(1), num(2), num(0), num(1), num(11), num(1), num(2), num(3), num(13), num(1), num(11)}), compareValues);

  // (a || b) && c
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl out = array()

    func t(id, v) {
      out.push(id)
      return v
    }

    out.push((t(1, 0) || t(2, 0)) && t(3, 0))
    out.push((t(1, 11) || t(2, 0)) && t(3, 0))
    out.push((t(1, 0) || t(2, 12)) && t(3, 0))
    out.push((t(1, 11) || t(2, 12)) && t(3, 0))
    out.push((t(1, 0) || t(2, 0)) && t(3, 13))
    out.push((t(1, 11) || t(2, 0)) && t(3, 13))
    out.push((t(1, 0) || t(2, 12)) && t(3, 13))
    out.push((t(1, 11) || t(2, 12)) && t(3, 13))

    out
  )", make_arr({num(1), num(2), num(0), num(1), num(3), num(0), num(1), num(2), num(3), num(0), num(1), num(3), num(0), num(1), num(2), num(0), num(1), num(3), num(13), num(1), num(2), num(3), num(13), num(1), num(3), num(13)}), compareValues);

  // a && (b || c)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl out = array()

    func t(id, v) {
      out.push(id)
      return v
    }

    out.push(t(1, 0) && (t(2, 0) || t(3, 0)))
    out.push(t(1, 11) && (t(2, 0) || t(3, 0)))
    out.push(t(1, 0) && (t(2, 12) || t(3, 0)))
    out.push(t(1, 11) && (t(2, 12) || t(3, 0)))
    out.push(t(1, 0) && (t(2, 0) || t(3, 13)))
    out.push(t(1, 11) && (t(2, 0) || t(3, 13)))
    out.push(t(1, 0) && (t(2, 12) || t(3, 13)))
    out.push(t(1, 11) && (t(2, 12) || t(3, 13)))

    out
  )", make_arr({num(1), num(0), num(1), num(2), num(3), num(0), num(1), num(0), num(1), num(2), num(12), num(1), num(0), num(1), num(2), num(3), num(13), num(1), num(0), num(1), num(2), num(12)}), compareValues);


  // (a || b) && (c || d)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl out = array()

    func t(id, v) {
      out.push(id)
      return v
    }

    out.push((t(1, 0) || t(2, 0)) && (t(3, 0) || t(4, 0)))
    out.push((t(1, 11) || t(2, 0)) && (t(3, 0) || t(4, 0)))
    out.push((t(1, 0) || t(2, 12)) && (t(3, 0) || t(4, 0)))
    out.push((t(1, 11) || t(2, 12)) && (t(3, 0) || t(4, 0)))
    out.push((t(1, 0) || t(2, 0)) && (t(3, 13) || t(4, 0)))
    out.push((t(1, 11) || t(2, 0)) && (t(3, 13) || t(4, 0)))
    out.push((t(1, 0) || t(2, 12)) && (t(3, 13) || t(4, 0)))
    out.push((t(1, 11) || t(2, 12)) && (t(3, 13) || t(4, 0)))
    out.push((t(1, 0) || t(2, 0)) && (t(3, 0) || t(4, 14)))
    out.push((t(1, 11) || t(2, 0)) && (t(3, 0) || t(4, 14)))
    out.push((t(1, 0) || t(2, 12)) && (t(3, 0) || t(4, 14)))
    out.push((t(1, 11) || t(2, 12)) && (t(3, 0) || t(4, 14)))
    out.push((t(1, 0) || t(2, 0)) && (t(3, 13) || t(4, 14)))
    out.push((t(1, 11) || t(2, 0)) && (t(3, 13) || t(4, 14)))
    out.push((t(1, 0) || t(2, 12)) && (t(3, 13) || t(4, 14)))
    out.push((t(1, 11) || t(2, 12)) && (t(3, 13) || t(4, 14)))

    out
  )", make_arr({num(1), num(2), num(0), num(1), num(3), num(4), num(0), num(1), num(2), num(3), num(4), num(0), num(1), num(3), num(4), num(0), num(1), num(2), num(0), num(1), num(3), num(13), num(1), num(2), num(3), num(13), num(1), num(3), num(13), num(1), num(2), num(0), num(1), num(3), num(4), num(14), num(1), num(2), num(3), num(4), num(14), num(1), num(3), num(4), num(14), num(1), num(2), num(0), num(1), num(3), num(13), num(1), num(2), num(3), num(13), num(1), num(3), num(13)}), compareValues);


  // a && b || c && d
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl out = array()

    func t(id, v) {
      out.push(id)
      return v
    }

    out.push(t(1, 0) && t(2, 0) || t(3, 0) && t(4, 0))
    out.push(t(1, 11) && t(2, 0) || t(3, 0) && t(4, 0))
    out.push(t(1, 0) && t(2, 12) || t(3, 0) && t(4, 0))
    out.push(t(1, 11) && t(2, 12) || t(3, 0) && t(4, 0))
    out.push(t(1, 0) && t(2, 0) || t(3, 13) && t(4, 0))
    out.push(t(1, 11) && t(2, 0) || t(3, 13) && t(4, 0))
    out.push(t(1, 0) && t(2, 12) || t(3, 13) && t(4, 0))
    out.push(t(1, 11) && t(2, 12) || t(3, 13) && t(4, 0))
    out.push(t(1, 0) && t(2, 0) || t(3, 0) && t(4, 14))
    out.push(t(1, 11) && t(2, 0) || t(3, 0) && t(4, 14))
    out.push(t(1, 0) && t(2, 12) || t(3, 0) && t(4, 14))
    out.push(t(1, 11) && t(2, 12) || t(3, 0) && t(4, 14))
    out.push(t(1, 0) && t(2, 0) || t(3, 13) && t(4, 14))
    out.push(t(1, 11) && t(2, 0) || t(3, 13) && t(4, 14))
    out.push(t(1, 0) && t(2, 12) || t(3, 13) && t(4, 14))
    out.push(t(1, 11) && t(2, 12) || t(3, 13) && t(4, 14))

    out
  )", make_arr({num(1), num(3), num(0), num(1), num(2), num(3), num(0), num(1), num(3), num(0), num(1), num(2), num(12), num(1), num(3), num(4), num(0), num(1), num(2), num(3), num(4), num(0), num(1), num(3), num(4), num(0), num(1), num(2), num(12), num(1), num(3), num(0), num(1), num(2), num(3), num(0), num(1), num(3), num(0), num(1), num(2), num(12), num(1), num(3), num(4), num(14), num(1), num(2), num(3), num(4), num(14), num(1), num(3), num(4), num(14), num(1), num(2), num(12)}), compareValues);


  // (a || b) && c || d
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl out = array()

    func t(id, v) {
      out.push(id)
      return v
    }

    out.push((t(1, 0) || t(2, 0)) && t(3, 0) || t(4, 0))
    out.push((t(1, 11) || t(2, 0)) && t(3, 0) || t(4, 0))
    out.push((t(1, 0) || t(2, 12)) && t(3, 0) || t(4, 0))
    out.push((t(1, 11) || t(2, 12)) && t(3, 0) || t(4, 0))
    out.push((t(1, 0) || t(2, 0)) && t(3, 13) || t(4, 0))
    out.push((t(1, 11) || t(2, 0)) && t(3, 13) || t(4, 0))
    out.push((t(1, 0) || t(2, 12)) && t(3, 13) || t(4, 0))
    out.push((t(1, 11) || t(2, 12)) && t(3, 13) || t(4, 0))
    out.push((t(1, 0) || t(2, 0)) && t(3, 0) || t(4, 14))
    out.push((t(1, 11) || t(2, 0)) && t(3, 0) || t(4, 14))
    out.push((t(1, 0) || t(2, 12)) && t(3, 0) || t(4, 14))
    out.push((t(1, 11) || t(2, 12)) && t(3, 0) || t(4, 14))
    out.push((t(1, 0) || t(2, 0)) && t(3, 13) || t(4, 14))
    out.push((t(1, 11) || t(2, 0)) && t(3, 13) || t(4, 14))
    out.push((t(1, 0) || t(2, 12)) && t(3, 13) || t(4, 14))
    out.push((t(1, 11) || t(2, 12)) && t(3, 13) || t(4, 14))

    out
  )", make_arr({num(1), num(2), num(4), num(0), num(1), num(3), num(4), num(0), num(1), num(2), num(3), num(4), num(0), num(1), num(3), num(4), num(0), num(1), num(2), num(4), num(0), num(1), num(3), num(13), num(1), num(2), num(3), num(13), num(1), num(3), num(13), num(1), num(2), num(4), num(14), num(1), num(3), num(4), num(14), num(1), num(2), num(3), num(4), num(14), num(1), num(3), num(4), num(14), num(1), num(2), num(4), num(14), num(1), num(3), num(13), num(1), num(2), num(3), num(13), num(1), num(3), num(13)}), compareValues);


  // a && (b || c && d)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl out = array()

    func t(id, v) {
      out.push(id)
      return v
    }

    out.push(t(1, 0) && (t(2, 0) || t(3, 0) && t(4, 0)))
    out.push(t(1, 11) && (t(2, 0) || t(3, 0) && t(4, 0)))
    out.push(t(1, 0) && (t(2, 12) || t(3, 0) && t(4, 0)))
    out.push(t(1, 11) && (t(2, 12) || t(3, 0) && t(4, 0)))
    out.push(t(1, 0) && (t(2, 0) || t(3, 13) && t(4, 0)))
    out.push(t(1, 11) && (t(2, 0) || t(3, 13) && t(4, 0)))
    out.push(t(1, 0) && (t(2, 12) || t(3, 13) && t(4, 0)))
    out.push(t(1, 11) && (t(2, 12) || t(3, 13) && t(4, 0)))
    out.push(t(1, 0) && (t(2, 0) || t(3, 0) && t(4, 14)))
    out.push(t(1, 11) && (t(2, 0) || t(3, 0) && t(4, 14)))
    out.push(t(1, 0) && (t(2, 12) || t(3, 0) && t(4, 14)))
    out.push(t(1, 11) && (t(2, 12) || t(3, 0) && t(4, 14)))
    out.push(t(1, 0) && (t(2, 0) || t(3, 13) && t(4, 14)))
    out.push(t(1, 11) && (t(2, 0) || t(3, 13) && t(4, 14)))
    out.push(t(1, 0) && (t(2, 12) || t(3, 13) && t(4, 14)))
    out.push(t(1, 11) && (t(2, 12) || t(3, 13) && t(4, 14)))

    out
  )", make_arr({num(1), num(0), num(1), num(2), num(3), num(0), num(1), num(0), num(1), num(2), num(12), num(1), num(0), num(1), num(2), num(3), num(4), num(0), num(1), num(0), num(1), num(2), num(12), num(1), num(0), num(1), num(2), num(3), num(0), num(1), num(0), num(1), num(2), num(12), num(1), num(0), num(1), num(2), num(3), num(4), num(14), num(1), num(0), num(1), num(2), num(12)}), compareValues);


  // a skipped operand must not be evaluated, even if it would throw
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func boom() { throw 1 }

    array(0 && boom(), 7 || boom(), (0 || 8) || boom())
  )", make_arr({num(0), num(7), num(8)}), compareValues);

  // short-circuit in the middle of an argument list and a subscript
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f(a, b, c) { return array(a, b, c) }
    decl arr = array(10, 20, 30)

    f(1, 0 || arr[1 && 2], 3 && 4)
  )", make_arr({num(1), num(30), num(4)}), compareValues);
}

TEST_BLOCK("Store Order | Member vs Subscript") {

  // member store: object first, then right-hand side
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()
    decl obj = namespace()

    func target() {
      log.push(1)
      return obj
    }
    func rhs() {
      log.push(2)
      return 7
    }

    target().x = rhs()

    array(log[0], log[1], obj.x)
  )", make_arr({num(1), num(2), num(7)}), compareValues);

  // subscript store: the same program shape must give the same order
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()
    decl arr = array(0)

    func target() {
      log.push(1)
      return arr
    }
    func rhs() {
      log.push(2)
      return 7
    }

    target()[0] = rhs()

    array(log[0], log[1], arr[0])
  )", make_arr({num(1), num(2), num(7)}), compareValues);

  // mixed chain: both targets left to right, then the value
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()
    decl obj = namespace()
    decl arr = array(0)

    func get_obj() {
      log.push(1)
      return obj
    }
    func get_arr() {
      log.push(2)
      return arr
    }
    func rhs() {
      log.push(3)
      return 9
    }

    get_obj().x = get_arr()[0] = rhs()

    array(log[0], log[1], log[2], obj.x, arr[0])
  )", make_arr({num(1), num(2), num(3), num(9), num(9)}), compareValues);

  // rebinding the variable on the right must not redirect the store
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl first = namespace()
    decl second = namespace()
    first.x = 0
    second.x = 0

    decl obj = first
    obj.x = (obj = second) && 5

    array(first.x, second.x)
  )", make_arr({num(5), num(0)}), compareValues);
}

TEST_BLOCK("Function Arguments | Left To Right") {

  // each argument sees the side effects of the ones before it
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 0
    func pack(a, b, c) { return array(a, b, c) }

    pack(x = x + 1, x = x * 10, x = x + 5)
  )", make_arr({num(1), num(10), num(15)}), compareValues);

  // a value already loaded is not changed by a later argument
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 1
    func pack(a, b, c) { return array(a, b, c) }

    pack(x, x = 2, x)
  )", make_arr({num(1), num(2), num(2)}), compareValues);

  // built-ins follow the same order
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 0

    array(x = x + 1, x = x + 1, x = x + 1)
  )", make_arr({num(1), num(2), num(3)}), compareValues);

  // the callee is evaluated before any argument
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func add(a, b) { return a + b }
    func callee() {
      log.push(1)
      return add
    }
    func first() {
      log.push(2)
      return 20
    }
    func second() {
      log.push(3)
      return 30
    }

    decl result = callee()(first(), second())

    array(log[0], log[1], log[2], result)
  )", make_arr({num(1), num(2), num(3), num(50)}), compareValues);

  // reassigning the function inside an argument does not change this call
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func add(a, b) { return a + b }
    func mul(a, b) { return a * b }

    decl f = add

    array(f(3, (f = mul) && 4), f(3, 4))
  )", make_arr({num(7), num(12)}), compareValues);
}


  TEST_BLOCK("Function call as an expression") {

    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      func add(a, b) { return a + b }
      func mul(a, b) { return a * b }



      (add || mul)(2, 3)
    )", makeNumber(5), compareValues);

    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      func add(a, b) { return a + b }
      func mul(a, b) { return a * b }



      (add && mul)(2, 3)
    )", makeNumber(6), compareValues);

  }

  TEST_BLOCK("Function Re-Definition") {

    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      func func1(a, b) { return a + b }
      func func1(a, b) { return a * b }



      func1(2, 3)
    )", makeNumber(6), compareValues);

  }

  TEST_BLOCK("Builtin Literals Basic Tests") {

    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      null
    )", makeNull(), compareValues);

    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      true
    )", makeBoolean(true), compareValues);

    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      false
    )", makeBoolean(false), compareValues);

    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      "a" + "b"
    )", make_str("ab"), compareValues);

    // String Methods OK
    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      decl a = "aaa"

      a.upper()
    )", make_str("AAA"), compareValues);

    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      decl a = "aaa"

      a.length()
    )", makeNumber(3), compareValues);

    // String Subscript OK
    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      decl a = "aaa"

      a[0]
    )", make_str("a"), compareValues);

    // Can't Mutate a string
    // Store Subscript is ignored and evalutes to null
    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      decl a = "aaa"

      a[0] = "b"

      a
    )", make_str("aaa"), compareValues);

  }

TEST_BLOCK("String Values | (Copy) Semantics") {

  // + builds a new string and leaves both operands alone
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = "x"
    decl b = a + "y"

    array(a, b)
  )", make_arr({make_str("x"), make_str("xy")}), compareValues);

  // equality compares contents
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    array("a" == "a", "a" == "b", "" == "")
  )", make_arr({makeBoolean(true), makeBoolean(false), makeBoolean(true)}), compareValues);

  // && and || return the operand, as with numbers
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    array("a" && "b", 0 || "x", "a" || "b")
  )", make_arr({make_str("b"), make_str("x"), make_str("a")}), compareValues);

  // strings through functions and nested calls
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func join(a, b) { return a + b }

    join("x", join("y", "z"))
  )", make_str("xyz"), compareValues);

  // String + While Loop | BruteForce Light Stress Test
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
decl combinations = array()

decl letters = "abc"

decl i = 0

while( i < letters.length() ) {

  combinations.push(
    letters[i]
  )

  decl ii = 0

  while( ii < letters.length() ) {

    combinations.push(
        letters[i] + letters[ii]
    )

    ii = ii + 1
  }

  i = i + 1
}
  combinations
  )", make_arr({
    make_str("a"), make_str("aa"), make_str("ab"), make_str("ac"),
    make_str("b"), make_str("ba"), make_str("bb"), make_str("bc"),
    make_str("c"), make_str("ca"), make_str("cb"), make_str("cc"),
  }), compareValues);


  // a string as a thrown value
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl r = ""

    try {
      throw "boo" + "m"
    } catch(e) {
      r = e
    }

    r
  )", make_str("boom"), compareValues);

  // escapes are decoded at runtime
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    "a\"b\\c\nd"
  )", make_str("a\"b\\c\nd"), compareValues);

  // a raw newline inside a literal
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    "a
b"
  )", make_str("a\nb"), compareValues);
}
TEST_BLOCK("Immutable Strings") {

  // + must not change its operands, even when the left one is shared
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = "x"
    decl b = a
    decl c = a + "y"

    array(a, b, c)
  )", make_arr({make_str("x"), make_str("x"), make_str("xy")}), compareValues);

  // your original test, rewritten without append
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl str1 = ""

    str1 = str1 + "bb"

    str1
  )", make_str("bb"), compareValues);

  // building in a loop by reassigning
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl s = ""
    decl i = 0

    while (i < 3) {
      s = s + "ab"
      i = i + 1
    }

    s
  )", make_str("ababab"), compareValues);

  // a method returns a new string and leaves the receiver alone
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl s = "abc"
    decl u = s.upper()

    array(s, u, s.upper().length())
  )", make_arr({make_str("abc"), make_str("ABC"), num(3)}), compareValues);

  // methods on every kind of receiver
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array("a")
    decl obj = namespace()
    obj.s = "b"

    array("c".upper(), arr[0].upper(), obj.s.upper(), ("d" + "e").upper())
  )", make_arr({make_str("C"), make_str("A"), make_str("B"), make_str("DE")}), compareValues);

  // a bound method stays attached to the value it was taken from
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl s = "a"
    decl f = s.upper

    s = "b"

    f()
  )", make_str("A"), compareValues);

  // Assignment OK | No Leaks
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl s = "a"
    decl f = 0

    f = s

    s = "mystr"

    array(f, s)
  )", make_arr({ make_str("a"), make_str("mystr") }), compareValues);

  // As Part of Array Copy OK | No Leaks
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl s = "a"
    decl f = 0

    decl arr = array(s, f)

    s = "bb"


    array(arr[0], s)
  )", make_arr({ make_str("a"), make_str("bb") }), compareValues);

  // As Function Argument Copy OK | No Leaks
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func func_str(a) {
      a = a + "b"
    }

    decl s = "a"

    func_str(s)


    s
  )", make_str("a"), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func func_str(a) {
      a = a + "b"
      return a
    }

    decl s = "a"

    func_str(s)
  )", make_str("ab"), compareValues);

  // As Function Argument Copy OK with no reassigning of a | No Leaks
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func func_str(a) {
      return a
    }

    decl s = "a"

    func_str(s)
  )", make_str("a"), compareValues);

  // a bound method on a temporary must keep that string alive
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl f = ("a" + "b").upper

    f()
  )", make_str("AB"), compareValues);

  // assignment replaces the variable's string and doesn't change the old one
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = "x"

    a + (a = "y")
  )", make_str("xy"), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = "x"

    array(a, a = "y", a)
  )", make_arr({make_str("x"), make_str("y"), make_str("y")}), compareValues);

  // a string made in an inner scope outlives that scope when thrown
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl r = ""

    try {
      decl t = "in" + "side"
      throw t
    } catch(e) {
      r = e
    }

    r
  )", make_str("inside"), compareValues);

  // ...and when returned from a function
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f() {
      decl s = "a" + "b"
      return s
    }

    f() + f()
  )", make_str("abab"), compareValues);

// each push keeps its own snapshot while s is reassigned
TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl s = ""
  decl keep = array()
  decl i = 0

  while (i < 3) {
    s = s + "a"
    keep.push(s)
    i = i + 1
  }

  keep
)", make_arr({make_str("a"), make_str("aa"), make_str("aaa")}), compareValues);

// self-assignment and overwriting a slot with a value derived from itself
TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl s = "ab"
  s = s

  decl arr = array("x")
  arr[0] = arr[0]
  arr[0] = arr[0] + s

  decl obj = namespace()
  obj.s = "p"
  obj.s = obj.s + obj.s

  array(s, arr[0], obj.s)
)", make_arr({make_str("ab"), make_str("xab"), make_str("pp")}), compareValues);

// a throw drops strings still waiting on the stack, repeated so leaks add up
TEST_DECL_PROGRAM_AND_COMPARE(R"(
  func boom() { throw "e" }

  decl i = 0
  decl caught = ""

  while (i < 100) {
    i = i + 1
    try {
      array("x" + "y", "z" + boom())
    } catch(e) {
      caught = e
    }
  }

  caught
)", make_str("e"), compareValues);

// locals holding strings are released on continue and on return from inside a loop
TEST_DECL_PROGRAM_AND_COMPARE(R"(
  func f() {
    decl i = 0
    while (1) {
      decl t = "a" + "b"
      i = i + 1
      if (i == 3) {
        return t + "!"
      }
      if (i == 1) {
        continue
      }
    }
  }

  f()
)", make_str("ab!"), compareValues);

// strings across recursive frames
TEST_DECL_PROGRAM_AND_COMPARE(R"(
  func rep(s, n) {
    if (n == 0) {
      return ""
    }
    return s + rep(s, n - 1)
  }

  rep("ab", 3)
)", make_str("ababab"), compareValues);

// equality: prefixes, case, and the empty string
TEST_DECL_PROGRAM_AND_COMPARE(R"(
  array("ab" == "abc", "abc" == "ab", "A" == "a", "" == "a")
)", make_arr({makeBoolean(false), makeBoolean(false), makeBoolean(false), makeBoolean(false)}), compareValues);

/*
// the cost you were worried about: loading a 1 MB string many times
// Passes but this test is intended for benchmarking :)
TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl s = "a"
  decl i = 0

  while (i < 20) {
    s = s + s
    i = i + 1
  }

  decl j = 0

  while (j < 100000) {
    decl t = s
    j = j + 1
  }

  s.length()
)", makeNumber(1048576), compareValues);
*/

}

TEST_BLOCK("Reference Counting | Edge Cases") {

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func ref1(arr) {

      return arr; // Reference counted Object Returns
   }

   decl arr1 = array(1, 2, 3)

   // Reference Back to 1 after discarding it: Pop_Top
   ref1(arr1)


   arr1
  )", make_arr({ num(1), num(2), num(3) }), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func ref1(arr) {

      // No return OK
   }

   decl arr1 = array(1, 2, 3)

   ref1(arr1)


   arr1
  )", make_arr({ num(1), num(2), num(3) }), compareValues);

TEST_BLOCK("Reference Counting | Move Hazards") {

  // the same object passed twice: neither argument may be moved-from
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f(x, y) {
      x.push(1)
      return y
    }

    decl a = array(0)
    decl r = f(a, a)

    r.push(2)

    a
  )", make_arr({num(0), num(1), num(2)}), compareValues);

  // chained assignment: every variable ends up on the same object
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = array(0)
    decl b = array(0)
    decl c = array(0)

    a = b = c = array(1)

    c.push(2)

    a
  )", make_arr({num(1), num(2)}), compareValues);

  // && and || return an operand itself (COPY + jump), not a duplicate
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = array(1)
    decl b = array(2)
    decl c = 1 && b
    decl d = 0 || a

    c.push(9)
    d.push(8)

    array(a, b)
  )", make_arr({make_arr({num(1), num(8)}), make_arr({num(2), num(9)})}), compareValues);

  // throwing a variable throws the same object, and the variable stays valid
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = array(1)

    try {
      throw a
    } catch(e) {
      e.push(2)
    }

    a
  )", make_arr({num(1), num(2)}), compareValues);

  // a thrown local outlives the frame it was created in
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f() {
      decl l = array(1)
      throw l
    }

    decl r = array()

    try {
      f()
    } catch(e) {
      r = e
    }

    r
  )", make_arr({num(1)}), compareValues);

  // a returned local is moved out; discarding it twice must not double free
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func make() {
      decl l = array(1)
      decl m = array(2)
      return l
    }

    make()
    make()

    decl x = make()
    x.push(5)

    x
  )", make_arr({num(1), num(5)}), compareValues);

  // returning a global directly must not move it out of its variable
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl g = array(1)

    func get() {
      return g
    }

    get()
    get()

    decl x = get()
    x.push(2)

    g
  )", make_arr({num(1), num(2)}), compareValues);

  // overwriting a slot drops one reference, not the object others still hold
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl inner = array(1)
    decl arr = array(inner, inner)

    arr[0] = array(2)
    arr[1].push(3)

    array(inner, arr[0], arr[1])
  )", make_arr({make_arr({num(1), num(3)}), make_arr({num(2)}), make_arr({num(1), num(3)})}), compareValues);

  // a member call on a call result, through recursive frames
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func pass(a, n) {
      if (n == 0) {
        return a
      }
      return pass(a, n - 1)
    }

    decl a = array()

    pass(a, 50).push(1)

    a
  )", make_arr({num(1)}), compareValues);

  // pending refcounted temporaries when a throw unwinds, repeated for leaks
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func boom() { throw 1 }

    decl i = 0

    while (i < 100) {
      i = i + 1
      try {
        array(array(1), array(2), boom())
      } catch(e) {
      }
    }

    i
  )", makeNumber(100), compareValues);

  // a bound method keeps its object alive after every variable is gone
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    // Note: This one fails in JavaScript due to the "o = 0"
    decl o = namespace()
    o.arr = array()

    decl p = o.arr.push
    o = 0 // Ref Count of the o namespace drops to zero and it cleans up all of its member

    p(1)
    p(2)

    5
  )", makeNumber(5), compareValues);
}


}

    TEST_BLOCK("Hash Table Tests") {

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl table = hash_table()

        table[0] = 100


        to_str(table)
      )", make_str(R"({0: 100})"), compareValues);


      // Array preserved in the hash table lookup
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl table = hash_table()

        table[0] = array(0)

        table[0][0] = 10


        to_str(table)
      )", make_str(R"({0: [10]})"), compareValues);

      // Reference Counting | Nested Hash Table preserved in the hash table lookup
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl table = hash_table()

        table[0] = hash_table()

        table[0][0] = 10


        to_str(table)
      )", make_str(R"({0: {0: 10}})"), compareValues);

      // Strings as Keys
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl table = hash_table()

        table["my_arr"] = array(0)


        to_str(table)
      )", make_str(R"({"my_arr": [0]})"), compareValues);


      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl table = hash_table()

        table["my_num_0"] = 0
        table["my_num_1"] = 1


        to_str(table.entries())
      )", make_str(R"([["my_num_0", 0], ["my_num_1", 1]])"), compareValues);

TEST_BLOCK("Hash Table | Keys and Values") {

  // empty table
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    to_str(hash_table())
  )", make_str(R"({})"), compareValues);

  // overwriting a key replaces the value
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = hash_table()

    t["a"] = 1
    t["a"] = 2

    to_str(t)
  )", make_str(R"({"a": 2})"), compareValues);

  // a store is an expression that evaluates to the stored value
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = hash_table()
    decl r = (t["a"] = 5)

    array(r, t["a"])
  )", make_arr({num(5), num(5)}), compareValues);

  // string keys match by contents, not by object identity
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = hash_table()

    t["ab"] = 1
    t["a" + "b"] = 2

    to_str(t)
  )", make_str(R"({"ab": 2})"), compareValues);

  // a number key and a string key that look alike are different keys
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = hash_table()

    t[1] = "num"
    t["1"] = "str"

    array(t[1], t["1"])
  )", make_arr({make_str("num"), make_str("str")}), compareValues);

  // many keys: forces rehashing; every key is still found
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = hash_table()
    decl i = 0

    while (i < 1000) {
      t[i] = i * 2
      i = i + 1
    }

    decl sum = 0
    i = 0

    while (i < 1000) {
      sum = sum + t[i]
      i = i + 1
    }

    sum
  )", makeNumber(999000), compareValues);

  // strings in values are printed escaped
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = hash_table()

    t["k"] = "a\"b"

    to_str(t)
  )", make_str(R"({"k": "a\"b"})"), compareValues);

  // nested tables
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = hash_table()

    t["a"] = hash_table()
    t["a"]["b"] = 1

    to_str(t)
  )", make_str(R"({"a": {"b": 1}})"), compareValues);
}

TEST_BLOCK("Hash Table | Evaluation and Lifetime") {

  // the key expression runs before the value expression, as for arrays
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = hash_table()
    decl i = 0

    t[i = 1] = (i = 2)

    array(i, t[1])
  )", make_arr({num(2), num(2)}), compareValues);

  // a table passed to a function is shared, like arrays
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func fill(t) {
      t["x"] = 1
    }

    decl t = hash_table()

    fill(t)

    to_str(t)
  )", make_str(R"({"x": 1})"), compareValues);

  // overwriting a value drops one reference, not the object others still hold
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(1)
    decl t = hash_table()

    t["a"] = arr
    t["a"] = 0

    array(arr, t["a"])
  )", make_arr({make_arr({num(1)}), num(0)}), compareValues);

  // a key made from a temporary string is found by an equal string later
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = hash_table()

    t["a" + "b"] = 1

    decl k = "ab"

    t[k]
  )", makeNumber(1), compareValues);

  // a throw while evaluating the value leaves the table unchanged
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func boom() { throw 1 }

    decl t = hash_table()
    decl i = 0

    while (i < 100) {
      i = i + 1
      try {
        t["k"] = array(1, boom())
      } catch(e) {
      }
    }

    to_str(t)
  )", make_str(R"({})"), compareValues);
}

TEST_BLOCK("Hash Table | Missing Keys") {

  // a missing key gives null
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = hash_table()

    t["nope"]
  )", makeNull(), compareValues);

  // a lookup must not insert the key (the C++ std::unordered_map::operator[] trap)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = hash_table()

    t["a"]
    t[1]
    t["a"]

    to_str(t)
  )", make_str(R"({})"), compareValues);

  // same check on a non-empty table, and through entries()
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = hash_table()

    t["a"] = 1
    t["b"]
    t[0]

    to_str(t.entries())
  )", make_str(R"([["a", 1]])"), compareValues);

  // keys of a different type don't match: 1 is not "1", and "a" is not "A"
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = hash_table()

    t[1] = "num"
    t["a"] = "lower"

    array(t["1"], t["A"], t[2])
  )", make_arr({makeNull(), makeNull(), makeNull()}), compareValues);

  // a missing key can be stored afterwards, and then it is found
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = hash_table()
    decl before = t["a"]

    t["a"] = 7

    array(before, t["a"])
  )", make_arr({makeNull(), num(7)}), compareValues);

  // the null from a lookup is a normal value, kept in variables and arrays
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = hash_table()
    decl arr = array(t["x"], t["y"])
    decl n = t["z"]

    array(arr, n)
  )", make_arr({make_arr({makeNull(), makeNull()}), makeNull()}), compareValues);
}

    }


    TEST_BLOCK("Expression Comma") {

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        1, 2, 3
      )", makeNumber(3), compareValues);

      // Left to Right Evaluation
      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl c = 0;

        c = 11, c
      )", makeNumber(11), compareValues);

TEST_BLOCK("Expression Comma | Semantics") {

  // evaluates left to right, value is the last one
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func t(id) {
      log.push(id)
      return id
    }

    t(1), t(2), t(3)

    log
  )", make_arr({num(1), num(2), num(3)}), compareValues);

  // as an operand, in parentheses
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = (1, 2, 3)

    x
  )", makeNumber(3), compareValues);

  // nesting and mixing
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    array(((1, 2), (3, 4)), (1, (2, 3), 4))
  )", make_arr({num(4), num(4)}), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    "a", "b"
  )", make_str("b"), compareValues);

  // comma has the lowest precedence: each side is a whole assignment
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = 0
    decl b = 0

    a = 1, b = 2

    array(a, b)
  )", make_arr({num(1), num(2)}), compareValues);

  // a = 1, 2 assigns 1 and evaluates to 2
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = 0
    decl r = (a = 1, 2)

    array(a, r)
  )", make_arr({num(1), num(2)}), compareValues);

  // && and || bind tighter than the comma
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    array((0 && 1, 2), (1 || 2, 3), (0, 1) && 2)
  )", make_arr({num(2), num(3), num(2)}), compareValues);
}

TEST_BLOCK("Expression Comma | Separators vs Operator") {

  // inside a call or array(), a bare comma separates; extra parentheses make it an operator
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f(x, y) { return x * 10 + y }

    array(f(1, 2), f((1, 2), 3))
  )", make_arr({num(12), num(23)}), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    array((1, 2), 3)
  )", make_arr({num(2), num(3)}), compareValues);

  // subscript
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(10, 20, 30)

    arr[0, 2]
  )", makeNumber(30), compareValues);

  // return
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f() {
      return 1, 2
    }

    f()
  )", makeNumber(2), compareValues);

  // loop and if conditions
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0
    decl n = 0

    while (i = i + 1, i < 4) {
      n = n + 1
    }

    array(i, n)
  )", make_arr({num(4), num(3)}), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl r = 0

    if (0, 1) {
      r = 5
    }

    r
  )", makeNumber(5), compareValues);
}

TEST_BLOCK("Expression Comma | Stack Hygiene") {

  // every discarded left operand must be popped, repeated so a leak adds up
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0

    while (i < 1000) {
      1, 2, 3
      i = i + 1
    }

    i
  )", makeNumber(1000), compareValues);

  // a throw in the middle drops the values already evaluated
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func boom() { throw 9 }

    decl r = 0

    try {
      1, boom(), 2
    } catch(e) {
      r = e
    }

    r
  )", makeNumber(9), compareValues);

  // Throws
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl r = 0

    try {
      throw 1, 2, 3
    } catch(e) {
      r = e
    }

    r
  )", makeNumber(3), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = 0
    decl b = 0
    decl r = 0

    try {
      throw a = 1, b = 2, 3
    } catch(e) {
      r = e
    }

    array(a, b, r)
  )", make_arr({ num(1), num(2), num(3) }), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = 0
    decl b = 0
    decl r = 0

    try {
      throw (a = 1, b = 2, 4)
    } catch(e) {
      r = e
    }

    array(a, b, r)
  )", make_arr({ num(1), num(2), num(4) }), compareValues);

  // discarded operands that hold references
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0

    while (i < 100) {
      array(1), namespace(), "a" + "b", i
      i = i + 1
    }

    i
  )", makeNumber(100), compareValues);
}



    }


  TEST_BLOCK("Unary Operators") {

    // Logical Not
    TEST_DECL_PROGRAM_AND_COMPARE(R"(
      !true
    )", makeBoolean(false), compareValues);
TEST_BLOCK("Logical Not | Basics") {

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    !true
  )", makeBoolean(false), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    !false
  )", makeBoolean(true), compareValues);

  // numbers: 0 is false, everything else is true
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    array(!1, !0, !5)
  )", make_arr({makeBoolean(false), makeBoolean(true), makeBoolean(false)}), compareValues);

  // the result is always a boolean, never the operand: !!5 is true, not 5
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    array(!!true, !!0, !!5, !!!true)
  )", make_arr({makeBoolean(true), makeBoolean(false), makeBoolean(true), makeBoolean(false)}), compareValues);

  // long chains: an even number of nots keeps the truth value, an odd number flips it
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    array(!!!!!!!!!!1, !!!!!!!!!1, !!!!!!!!!!0, !!!!!!!!!0)
  )", make_arr({makeBoolean(true), makeBoolean(false), makeBoolean(false), makeBoolean(true)}), compareValues);

  // as a function result and a toggle
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func f(x) { return !x }

    decl flag = true
    decl i = 0

    while (i < 5) {
      flag = !flag
      i = i + 1
    }

    array(f(0), f(1), flag)
  )", make_arr({makeBoolean(true), makeBoolean(false), makeBoolean(false)}), compareValues);

  // as a condition
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl n = 0
    decl done = 0

    while (!done) {
      n = n + 1

      if (n == 3) {
        done = 1
      }
    }

    n
  )", makeNumber(3), compareValues);
}

TEST_BLOCK("Logical Not | Precedence and Right-to-Left") {

  // ! binds tighter than && and ||: (!0) && 0, not !(0 && 0)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    array(!0 && 0, !0 && 7, !1 || 5, !0 || 5)
  )", make_arr({num(0), num(7), num(5), makeBoolean(true)}), compareValues);

  // parentheses change the grouping
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    array(!(0 && 7), !(1 && 7), !(0 || 0))
  )", make_arr({makeBoolean(true), makeBoolean(false), makeBoolean(true)}), compareValues);

  // postfix operators bind tighter than !: !(arr[0]), !(obj.x), !(f()), !(make()[0])
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0, 1)
    decl obj = namespace()
    obj.x = 0

    func zero() { return 0 }
    func make() { return array(0) }

    array(!arr[0], !arr[1], !!arr[1], !obj.x, !zero(), !make()[0])
  )", make_arr({makeBoolean(true), makeBoolean(false), makeBoolean(true),
                makeBoolean(true), makeBoolean(true), makeBoolean(true)}), compareValues);

  // the operand can be an assignment or a comma expression
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = 5

    array(!(a = 0), a, !(1, 0), !(0, 1))
  )", make_arr({makeBoolean(true), num(0), makeBoolean(true), makeBoolean(false)}), compareValues);

  // ! is not a binary operator, so a line starting with ! is a new statement
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = 1
    decl b = 0

    a
    !b
  )", makeBoolean(true), compareValues);

  // operands are evaluated left to right, and || / && still short-circuit around !
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func t(v) {
      log.push(v)
      return v
    }

    !t(0) || !t(1)
    !t(1) || !t(0)
    t(1) && !t(2)

    log
  )", make_arr({num(0), num(1), num(0), num(1), num(2)}), compareValues);

  // the skipped side must not run
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func boom() { throw 1 }

    array(!(0 && boom()), !0 || boom(), !1 && boom())
  )", make_arr({makeBoolean(true), makeBoolean(true), makeBoolean(false)}), compareValues);
}

TEST_BLOCK("Logical Not | Stack Hygiene") {

  // a discarded result is popped, repeated so a leak adds up
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0

    while (i < 1000) {
      !1
      !!0
      i = i + 1
    }

    i
  )", makeNumber(1000), compareValues);

  // a throw inside the operand drops what is on the stack.
  // This is related to the #112 issue
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func boom() { throw 9 }

    decl r = 0

    try {
      array(1, 2, !boom())
    } catch(e) {
      r = e
    }

    r
  )", makeNumber(9), compareValues);
}

  }

TEST_BLOCK("Ternary | VM") {

  // either branch, as a value
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    array(1 ? 2 : 3, 0 ? 2 : 3)
  )", make_arr({num(2), num(3)}), compareValues);

  // temporaries waiting on the stack on both sides of the ternary
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl c = 0

    array(10, c ? 20 : 30, 40, c || 1 ? 50 : 60)
  )", make_arr({num(10), num(30), num(40), num(50)}), compareValues);

  // only the chosen branch and the condition run, in this order
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func t(v) {
      log.push(v)
      return v
    }

    t(0) ? t(1) : (t(0) ? t(2) : t(3))
    t(1) ? t(4) : t(5)

    log
  )", make_arr({num(0), num(0), num(3), num(1), num(4)}), compareValues);

  // right-associative grouping changes the result
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    array(1 ? 2 : 3 ? 4 : 5, 0 ? 2 : 0 ? 4 : 5, 0 ? 1 : 1 ? 2 : 3)
  )", make_arr({num(2), num(5), num(2)}), compareValues);

  // assignment in either branch
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = 0
    decl b = 0

    0 ? a = 1 : b = 2
    1 ? a = a + 10 : b = 99

    array(a, b)
  )", make_arr({num(10), num(2)}), compareValues);

  // the ternary as a callee, an index and an operand
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func inc(x) { return x + 1 }
    func dec(x) { return x - 1 }

    decl arr = array(10, 20, 30)

    array((1 ? inc : dec)(5), (0 ? inc : dec)(5), arr[1 ? 2 : 0], (1 ? 3 : 4) * 2)
  )", make_arr({num(6), num(4), num(30), num(6)}), compareValues);

  // nested in the middle branch
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    array(1 ? 0 ? 1 : 2 : 3, 0 ? 0 ? 1 : 2 : 3)
  )", make_arr({num(2), num(3)}), compareValues);

  // The #112 Issue: a throw in a branch drops the temporaries already pushed
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func boom() { throw 9 }

    decl r = 0

    try {
      array(1, 2, 1 ? boom() : 0)
    } catch(e) {
      r = e
    }

    r
  )", makeNumber(9), compareValues);

  // discarded results, repeated so a leaked value adds up
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl i = 0

    while (i < 1000) {
      1 ? 2 : 3
      0 ? array(1) : "a" + "b"
      i = i + 1
    }

    i
  )", makeNumber(1000), compareValues);

  // Factorial Function with ternary conditional
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func factorial (n) {
      return (n <= 1) ? 1 : n * factorial(n - 1);
    }

    factorial(5)
  )", makeNumber(120), compareValues);


TEST_BLOCK("Ternary | Order of Evaluation") {

  // condition first, then only the chosen branch
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func t(v) {
      log.push(v)
      return v
    }

    t(1) ? t(2) : t(3)
    t(0) ? t(4) : t(5)

    log
  )", make_arr({num(1), num(2), num(0), num(5)}), compareValues);

  // a chain: each condition runs only if the previous one was false
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func t(v) {
      log.push(v)
      return v
    }

    t(0) ? t(1) : t(0) ? t(2) : t(0) ? t(3) : t(4)
    t(0) ? t(1) : t(7) ? t(8) : t(9)

    log
  )", make_arr({num(0), num(0), num(0), num(4), num(0), num(7), num(8)}), compareValues);

  // the whole || / && / comma expression before ? is the condition
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func t(v) {
      log.push(v)
      return v
    }

    t(1) && t(0) ? t(2) : t(3)
    t(0) || t(1) ? t(4) : t(5)
    decl c = (t(6), t(0)) ? t(7) : t(8)

    log
  )", make_arr({num(1), num(0), num(3), num(0), num(1), num(4), num(6), num(0), num(8)}), compareValues);

  // nested ternaries: in the condition, in the middle branch, and written without parentheses
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func t(v) {
      log.push(v)
      return v
    }

    decl a = (t(1) ? t(0) : t(1)) ? t(2) : t(3)
    t(1) ? (t(0) ? t(2) : t(3)) : t(4)
    t(1) ? t(0) ? t(2) : t(3) : t(4)

    log
  )", make_arr({num(1), num(0), num(3), num(1), num(0), num(3), num(1), num(0), num(3)}), compareValues);

  // it runs at its own position inside a bigger expression
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func t(v) {
      log.push(v)
      return v
    }

    decl r = t(1) + (t(0) ? t(2) : t(3)) + t(4)

    array(r, log)
  )", make_arr({num(8), make_arr({num(1), num(0), num(3), num(4)})}), compareValues);

  // as a store target index and as a store value
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()
    decl arr = array(0, 0, 0, 0, 0)

    func t(v) {
      log.push(v)
      return v
    }

    func get_arr(v) {
      log.push(v)
      return arr
    }

    get_arr(1)[t(2) ? t(3) : t(4)] = t(5)
    arr[t(4)] = t(0) ? t(7) : t(8)

    array(log, arr[3], arr[4])
  )", make_arr({make_arr({num(1), num(2), num(3), num(5), num(4), num(0), num(8)}), num(5), num(8)}), compareValues);

  // a side effect in the condition is visible in the branches
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 0
    decl y = 0

    array((x = 1) ? x : 99, (y = 0) ? 1 : y + 5)
  )", make_arr({num(1), num(5)}), compareValues);

  // a skipped branch must not run, even if it would throw
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func boom() { throw 1 }

    array(1 ? 7 : boom(), 0 ? boom() : 8)
  )", make_arr({num(7), num(8)}), compareValues);

  // a throw in the condition means neither branch runs
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func boom() { throw 9 }

    func t(v) {
      log.push(v)
      return v
    }

    decl r = 0

    try {
      boom() ? t(1) : t(2)
    } catch(e) {
      r = e
    }

    array(r, log)
  )", make_arr({num(9), make_arr({})}), compareValues);
}

}

TEST_BLOCK("Order of Evaluation | Operators") {

  // operands run left to right whatever the precedence: * runs first, but t(1) is called first
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func t(v) {
      log.push(v)
      return v
    }

    t(1) + t(2) * t(3)
    t(1) * t(2) + t(3)
    t(1) - t(2) - t(3)
    t(1) < t(2)
    t(1) == t(2)

    log
  )", make_arr({num(1), num(2), num(3), num(1), num(2), num(3), num(1), num(2), num(3),
                num(1), num(2), num(1), num(2)}), compareValues);

  // && binds tighter than ||, but evaluation is still left to right with short-circuiting
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func t(v) {
      log.push(v)
      return v
    }

    t(0) || t(0) && t(3)
    t(0) || t(1) && t(4)
    t(1) && t(0) || t(5)

    log
  )", make_arr({num(0), num(0), num(0), num(1), num(4), num(1), num(0), num(5)}), compareValues);

  // a variable read before a later assignment in the same expression
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 1
    decl y = 1

    x = x + (x = 5)

    array(x, y + (y = 5) + y)
  )", make_arr({num(6), num(11)}), compareValues);

  // string concatenation chain
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func t(v) {
      log.push(v)
      return v
    }

    decl s = t("a") + t("b") + t("c")

    array(s, log)
  )", make_arr({make_str("abc"), make_arr({make_str("a"), make_str("b"), make_str("c")})}), compareValues);

  // the loop condition runs before every iteration, including the last one
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func t(v) {
      log.push(v)
      return v
    }

    decl i = 0

    while (t(i) < 2) {
      i = i + 1
    }

    log
  )", make_arr({num(0), num(1), num(2)}), compareValues);
}


TEST_BLOCK("Order of Evaluation | Calls, Members, Subscripts, Stores") {

  // nested calls: arguments left to right, inner calls before the outer one
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    func t(v) {
      log.push(v)
      return v
    }

    func f(a, b, c) { return a }
    func g(a, b) { return a }

    f(t(1), g(t(2), t(3)), t(4))
    array(t(5), t(6), t(7))

    log
  )", make_arr({num(1), num(2), num(3), num(4), num(5), num(6), num(7)}), compareValues);

  // the receiver is evaluated before the arguments of a method call
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()
    decl obj = namespace()

    func t(v) {
      log.push(v)
      return v
    }

    func add(a, b) { return a + b }

    func get() {
      log.push(1)
      return obj
    }

    obj.f = add

    get().f(t(2), t(3))

    log
  )", make_arr({num(1), num(2), num(3)}), compareValues);

  // subscript: object, then index
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()
    decl arr = array(10, 20, 30)

    func t(v) {
      log.push(v)
      return v
    }

    func get() {
      log.push(1)
      return arr
    }

    get()[t(2)]

    log
  )", make_arr({num(1), num(2)}), compareValues);

  // stores: target pieces left to right, then the value
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()
    decl obj = namespace()
    decl arr = array(0, 0, 0, 0, 0)
    decl tbl = hash_table()

    func t(v) {
      log.push(v)
      return v
    }

    func get(v) {
      log.push(v)
      return obj
    }

    func get_arr(v) {
      log.push(v)
      return arr
    }

    func get_tbl(v) {
      log.push(v)
      return tbl
    }

    get(1).x = t(2)

    get_arr(3)[t(4)] = t(5)
    get_tbl(6)[t(7)] = t(8)

    log
  )", make_arr({num(1), num(2), num(3), num(4), num(5), num(6), num(7), num(8)}), compareValues);

  // return 0;

  // chained stores
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()
    decl a = array(0, 0, 0, 0)
    decl b = array(0, 0, 0, 0)

    func t(v) {
      log.push(v)
      return v
    }

    a[t(1)] = b[t(2)] = t(3)

    array(log, a[1], b[2])
  )", make_arr({make_arr({num(1), num(2), num(3)}), num(3), num(3)}), compareValues);
}

TEST_BLOCK("Lambda | VM") {

  // Lambda can access built-ins
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl my_l = lambda() {
      return array(1, 2, 3)
    }

    my_l()
  )", make_arr({ num(1), num(2), num(3) }), compareValues);

  // Global Variable lookup from within the lambda 
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl d = 10;

    decl my_l = lambda (d1, d2) {

      return lambda (a, b) {
        return lambda(a1, b2) {
          return d
        }
      }

    }

    my_l(1, 2)(3, 4)(5, 6)
  )", makeNumber(10), compareValues);

  // Local Variables merge with parent lambdas up the lambda tree
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func func1() {
      decl d = 10;

      decl my_l = lambda (d1, d2) {
        return lambda (a, b) {
          return lambda(a1, b2) {
            return d
          }
        }

      }

      return my_l
    }

    func1()(1, 2)(3, 4)(5, 6)
  )", makeNumber(10), compareValues);

  // Immediately invoked lambda function expression OK
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl c = 1

    ;(lambda() {
      c = 2
    })()
  )", makeNull(), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl c = 1

    ;(lambda() {
      c = 2
      return c
    })()
  )", makeNumber(2), compareValues);

  // NOTE: stack_machine empty as it pops the lambda expression.
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl c = 1

    ;(lambda() {
      c = 2
      return c
    })
  )", makeNull(), [](const Value&, const Value&) { return true; });

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl c = 1

    lambda() {
      c = 2
      return c
    }
  )", makeNull(), [](const Value&, const Value&) { return true; });

  // Lambda doesn't capture the outer variable with the same name
  // Variable in the first scope in the name resolution is not shadowed.
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl c = 1

    decl my_l = lambda(c) {
      return c
    }

    my_l(20)
  )", makeNumber(20), compareValues);

  // 1. Looks up a top level variable and uses its own parameters
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl d = 1

    decl c = lambda(a, b) {
      return a + b + d
    }

    c(1, 2)
  )", makeNumber(4), compareValues);

  // 2. a factory captures its parameter; two instances stay independent
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func adder(n) {
      return lambda(x) {
        return x + n
      }
    }

    decl add3 = adder(3)
    decl add10 = adder(10)

    array(add3(1), add10(1), add3(add10(0)))
  )", make_arr({num(4), num(11), num(13)}), compareValues);

  // 3. calling the result of a call directly
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func adder(n) {
      return lambda(x) {
        return x + n
      }
    }

    adder(3)(4)
  )", makeNumber(7), compareValues);

  // 4. an outer function's local and a top level variable, through a middle lambda
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl d = 5

    decl f = lambda(x) {
      decl m = x * 2
      return lambda(y) {
        return m + d + y
      }
    }

    decl g = f(3)
    decl h = f(10)

    array(g(1), h(1), g(100))
  )", make_arr({num(12), num(26), num(111)}), compareValues);

  // 5. the middle lambda only carries "d" for the inner one
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl d = 5

    decl f = lambda(x) {
      return lambda(y) {
        return y + d
      }
    }

    decl g = f(0)
    g(10)
  )", makeNumber(15), compareValues);

  // 6. shared state through a captured array, seen by two lambdas
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func func1() {
      decl c = array(0)

      decl inc = lambda() {
        c[0] = c[0] + 1
        return c[0]
      }

      decl get = lambda() {
        return c[0]
      }

      return array(inc(), inc(), get(), inc(), get())
    }
    
    func1()
  )", make_arr({num(1), num(2), num(2), num(3), num(3)}), compareValues);

  // 7. every factory call makes its own array
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    func make_counter() {
      decl c = array(0)
      return lambda() {
        c[0] = c[0] + 1
        return c[0]
      }
    }

    decl a = make_counter()
    decl b = make_counter()

    array(a(), a(), b(), b(), a())
  )", make_arr({num(1), num(2), num(1), num(2), num(3)}), compareValues);

  // 8. the captured array outlives the function that created it
  //    and the outside code sees the lambda's writes
  TEST_DECL_PROGRAM_AND_COMPARE(R"(

    func func1() {
      decl a = array()

      decl push = lambda(v) {
        a.push(v)
      }

      push(1)
      push(2)
      push(3)

      return a
    }
    
    func1()
  )", make_arr({num(1), num(2), num(3)}), compareValues);

  // 9. a lambda passed to and returned from another lambda
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl twice = lambda(f) {
      return lambda(x) {
        return f(f(x))
      }
    }

    decl inc = lambda(x) {
      return x + 1
    }

    decl g = twice(inc)
    decl h = twice(g)

    array(g(5), h(5))
  )", make_arr({num(7), num(9)}), compareValues);

  // 10. lambdas created in a loop each keep their own value
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl fs = array()
    decl i = 0

    while (i < 3) {
      decl j = i * 10
      fs.push(lambda() {
        return j
      })
      i = i + 1
    }

    array(fs[0](), fs[1](), fs[2]())
  )", make_arr({num(0), num(10), num(20)}), compareValues);

  // 11. a lambda that returns nothing gives null
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl f = lambda() {
    }

    f()
  )", makeNull(), compareValues);

  // 12. a lambda that never captures anything
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl sq = lambda(x) {
      return x * x
    }

    array(sq(3), sq(sq(2)))
  )", make_arr({num(9), num(16)}), compareValues);

  // 13. a throw inside a lambda unwinds to the caller's catch
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl boom = lambda(v) {
      throw v
    }

    decl r = 0

    try {
      boom("bang")
    } catch (e) {
      r = e
    }

    r
  )", make_str("bang"), compareValues);

  // 14. temporaries on the stack while a lambda throws through them
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl boom = lambda() {
      throw 7
    }

    decl r = 0

    try {
      r = array(1, 2, boom(), 3)
    } catch (e) {
      r = e
    }

    r
  )", makeNumber(7), compareValues);

  // 15. arguments are evaluated left to right when the callee is a lambda
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl t = lambda(v) {
      log.push(v)
      return v
    }

    decl f = lambda(a, b, c) {
      return a + b + c
    }

    f(t(1), t(2), t(3))
    log
  )", make_arr({num(1), num(2), num(3)}), compareValues);

TEST_BLOCK("Lambda | Recursion") {

  // 1. the lambda receives itself as a parameter
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl fact = lambda(self, n) {
      if (n < 2) {
        return 1
      }
      return n * self(self, n - 1)
    }

    array(fact(fact, 0), fact(fact, 1), fact(fact, 5), fact(fact, 10))
  )", make_arr({num(1), num(1), num(120), num(3628800)}), compareValues);






  // 10. a recursive lambda calling a func that calls the lambda back
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl h = array(0)

    func step(n) {
      return h[0](n - 1)
    }

    h[0] = lambda(n) {
      if (n < 1) {
        return 0
      }
      return n + step(n)
    }

    h[0](5)
  )", makeNumber(15), compareValues);

}

}

TEST_BLOCK("Lambda | VM | Block Scopes") {

  // 1. the reported case: a lambda created in a catch captures the catch parameter
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl safe = lambda(f) {
      try {
        return f()
      } catch (e) {
        return lambda() {
          return e
        }
      }
    }

    decl ok = lambda() {
      return 1
    }

    decl bad = lambda() {
      throw 5
    }

    decl later = safe(bad)

    array(safe(ok), later())
  )", make_arr({num(1), num(5)}), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0)

    decl e = 1 // Making sure the global is not captured or loaded (if within the scope with the shadow variable (name))!

    decl safe = lambda(f) {
      try {
        return f()
      } catch (e) {
        arr[0] = lambda() {
          return e
        }
      }
    }

    decl ok = lambda() {
      return 1
    }

    decl bad = lambda() {
      throw 5
    }

    safe(bad)

    arr[0]()
  )", makeNumber(5), compareValues);


  TEST_DECL_PROGRAM_AND_COMPARE(R"(

    decl arr = array()

    func func1() {
      decl e = 0
      try {
        throw 1
      } catch (e) {
        arr.push(
          lambda() { return e }
        )
      }
      arr.push(
        lambda() { return e }
      )
    }

    func1()

    array( arr[0](), arr[1]() )
  )", make_arr({ num(1), num(0) }), compareValues);

  // Lambda parent merged with all the children
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
      func func1() {
        decl a = 1;
        decl b = 2;
        decl c = 3;
        decl d = 4;

        decl main_lambda = lambda() {

          decl l1 = lambda() {
            return a
          }

          decl l2 = lambda() {
            return b
          }

          decl l3 = lambda() {
            return c
          }

          decl l4 = lambda() {
            return d
          }

          return array(l1, l2, l3, l4)

        }

        return main_lambda
      }

      decl l_generate = func1()

      decl arr = l_generate()

      array( arr[0](), arr[1](), arr[2](), arr[3]() )

  )", make_arr({ num(1), num(2), num(3), num(4) }), compareValues);

  // 2. a decl in an if block, captured in the block, called after the function returned
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = lambda(p) {
      if (1) {
        decl x = 7
        return lambda() {
          return x
        }
      }
    }

    decl f = a(0)
    f()
  )", makeNumber(7), compareValues);

  // 3. a decl in a while block: every iteration's lambda keeps its own value
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = lambda(p) {
      decl fs = array()
      decl i = 0

      while (i < 3) {
        decl x = i * 10
        fs.push(lambda() {
          return x
        })
        i = i + 1
      }

      return fs
    }

    decl fs = a(0)
    array(fs[0](), fs[1](), fs[2]())
  )", make_arr({num(0), num(10), num(20)}), compareValues);

  // 4. a decl in a try block
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = lambda(p) {
      try {
        decl x = 5
        return lambda() {
          return x
        }
      } catch (e) {
        return 0
      }
    }

    decl f = a(0)
    f()
  )", makeNumber(5), compareValues);

  // 5. a decl in a catch block next to the catch parameter
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = lambda(p) {
      try {
        throw 3
      } catch (e) {
        decl y = e + 10
        return array(
          lambda() {
            return y
          },
          lambda() {
            return e
          }
        )
      }
    }

    decl r = a(0)
    array(r[0](), r[1]())
  )", make_arr({num(13), num(3)}), compareValues);

  // 6. the catch parameter reached from an if nested in the catch
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = lambda(p) {
      try {
        throw 4
      } catch (e) {
        if (1) {
          return lambda() {
            return e
          }
        }
      }
    }

    decl f = a(0)
    f()
  )", makeNumber(4), compareValues);

  // 7. deeply nested: if in try in while, and if in catch in while
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = lambda(p) {
      decl out = array()
      decl n = 0

      while (n < 1) {
        decl w = 1

        try {
          decl t = 2
          if (1) {
            decl i = 3
            out.push(lambda() {
              return i * 100 + t * 10 + w
            })
            throw 0
          }
        } catch (e) {
          decl c = 4
          if (1) {
            out.push(lambda() {
              return c * 100 + e * 10 + w
            })
          }
        }

        n = n + 1
      }

      return out
    }

    decl r = a(0)
    array(r[0](), r[1]())
  )", make_arr({num(321), num(401)}), compareValues);

  // 8. a decl in a sibling block does not leak: the later lambda sees the outer x
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 100

    decl a = lambda(p) {
      if (1) {
        decl x = 1
        x
      }
      return lambda() {
        return x
      }
    }

    decl f = a(0)
    f()
  )", makeNumber(100), compareValues);

  // 9. a decl in a try block is not visible in the catch block
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 100

    decl a = lambda(p) {
      try {
        decl x = 1
        throw 0
      } catch (e) {
        return lambda() {
          return x
        }
      }
    }

    decl f = a(0)
    f()
  )", makeNumber(100), compareValues);

  // 10. the catch parameter is not visible in the try block
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl e = 100

    decl a = lambda(p) {
      try {
        return lambda() {
          return e
        }
      } catch (e) {
        return 0
      }
    }

    decl f = a(0)
    f()
  )", makeNumber(100), compareValues);

  // 11. the same, but the throw happens after the lambda is created
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl e = 100

    decl a = lambda(p) {
      decl f = 0

      try {
        f = lambda() {
          return e
        }
        throw 7
      } catch (e) {
        return array(f(), e)
      }
    }

    a(0)
  )", make_arr({num(100), num(7)}), compareValues);

  // 12. the catch parameter is not visible after the catch block
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl e = 100

    decl a = lambda(p) {
      try {
        throw 1
      } catch (e) {
        e
      }
      return lambda() {
        return e
      }
    }

    decl f = a(0)
    f()
  )", makeNumber(100), compareValues);

  // 13. the catch parameter shadows an outer variable of the same name
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl e = 100

    decl a = lambda(p) {
      try {
        throw 8
      } catch (e) {
        return lambda() {
          return e
        }
      }
    }

    decl f = a(0)
    f()
  )", makeNumber(8), compareValues);

  // 14. two catch blocks with the same parameter name
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = lambda(p) {
      decl r = array()

      try {
        throw 1
      } catch (e) {
        r.push(lambda() {
          return e
        })
      }

      try {
        throw 2
      } catch (e) {
        r.push(lambda() {
          return e
        })
      }

      return r
    }

    decl r = a(0)
    array(r[0](), r[1]())
  )", make_arr({num(1), num(2)}), compareValues);

  // 15. a block decl shadows a parameter; after the block the parameter is visible again
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = lambda(x) {
      if (1) {
        decl x = 2
        return lambda() {
          return x
        }
      }
    }

    decl b = lambda(x) {
      if (1) {
        decl x = 2
        x
      }
      return lambda() {
        return x
      }
    }

    decl fa = a(1)
    decl fb = b(1)

    array(fa(), fb())
  )", make_arr({num(2), num(1)}), compareValues);

  // 16. a block decl shadows an outer variable that is also used after the block
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl d = 100

    decl a = lambda(p) {
      decl f = 0

      if (1) {
        decl d = 1
        f = lambda() {
          return d
        }
      }

      return array(f(), d)
    }

    a(0)
  )", make_arr({num(1), num(100)}), compareValues);

  // 17. a lambda parameter shadows a block variable
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = lambda(p) {
      if (1) {
        decl x = 1
        decl f = lambda(x) {
          return x + 1
        }
        return f(10)
      }
    }

    a(0)
  )", makeNumber(11), compareValues);

  // 18. a block variable carried through a middle lambda
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl a = lambda(p) {
      if (1) {
        decl m = 5
        return lambda() {
          return lambda() {
            return m
          }
        }
      }
    }

    decl f = a(0)
    decl g = f()
    g()
  )", makeNumber(5), compareValues);

  // 19. a block variable and an outer variable in one inner lambda
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl t = 100

    decl a = lambda(p) {
      while (1) {
        decl b = 1
        return lambda() {
          return b * 1000 + t
        }
      }
    }

    decl f = a(0)
    f()
  )", makeNumber(1100), compareValues);

  // 20. a while body declares a variable named like the condition's outer variable
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl c = 1

    decl a = lambda(p) {
      decl f = 0

      while (c) {
        decl c = 5
        f = lambda() {
          return c
        }
        break
      }

      return f()
    }

    a(0)
  )", makeNumber(5), compareValues);

  // 21. a top level if block (no enclosing lambda)
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl r = 0

    if (1) {
      decl x = 7
      r = lambda() {
        return x
      }
    }

    r()
  )", makeNumber(7), compareValues);

  // 22. a top level while block: one lambda per iteration
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl fs = array()
    decl i = 0

    while (i < 3) {
      decl x = i + 1
      fs.push(lambda() {
        return x
      })
      i = i + 1
    }

    array(fs[0](), fs[1](), fs[2]())
  )", make_arr({num(1), num(2), num(3)}), compareValues);

  // 23. a top level catch: the catch parameter and the outer variable of the same name
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl e = 100
    decl f = 0

    try {
      throw 1
    } catch (e) {
      f = lambda() {
        return e
      }
    }

    decl g = lambda() {
      return e
    }

    array(f(), g())
  )", make_arr({num(1), num(100)}), compareValues);

  // 24. the scope stack is back to normal afterwards: a function called after all these blocks
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl run = lambda() {
      decl out = array()
      decl i = 0

      while (i < 4) {
        try {
          if (i == 2) {
            throw i
          }
          decl ok = i
          out.push(lambda() {
            return ok
          })
        } catch (e) {
          decl bad = e * 10
          out.push(lambda() {
            return bad
          })
        }
        i = i + 1
      }

      return out
    }

    decl r = run()
    array(r[0](), r[1](), r[2](), r[3](), run()[0]())
  )", make_arr({num(0), num(1), num(20), num(3), num(0)}), compareValues);

  // The catch parameter shadows an outer variable of the same name
  // HOWEVER, it should still be captured and the runtime decides its value by the runtime lookup by the level.
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
      func func1() {
        decl arr = array()
        decl e = 0
        decl a = lambda(p) {
          try {
            throw 1
          } catch (e) {
            arr.push(
              lambda() { return e }
            )
          }
        }
        a(1)

        return array(arr[0](), e)
      }

      func1();
  )", make_arr({ num(1), num(0) }), compareValues);

  // Lambda Captures the local value OK
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
      decl arr = array()

      decl d = 0
      decl a = lambda(p) {
        if (1) {
          decl d = 1
          arr.push(lambda() { return d })
        }
        return d
      }

      array(a(null), arr[0]())
  )", make_arr({ num(0), num(1) }), compareValues);

  TEST_DECL_PROGRAM_AND_COMPARE(R"(
      func func1() {
        decl arr = array()

        decl d = 0
        decl a = lambda(p) {
          if (1) {
            decl d = 1
            arr.push(lambda() { return d })
          }
          return d
        }

        return array(a(null), arr[0]())
      }

      func1()
  )", make_arr({ num(0), num(1) }), compareValues);

}

TEST_BLOCK("Lambda | VM | Globals Are Not Captured") {

  // 1. a lambda reads the global live: the later assignment is visible
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 1

    decl f = lambda() {
      return x
    }

    decl before = f()
    x = 2
    array(before, f())
  )", make_arr({num(1), num(2)}), compareValues);

  // 2. a lambda assigns the global
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 1

    decl set = lambda() {
      x = 5
    }

    set()
    x
  )", makeNumber(5), compareValues);

  // 3. a global counter changed by a lambda, read inside and outside
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl count = 0

    decl inc = lambda() {
      count = count + 1
      return count
    }

    array(inc(), inc(), count, inc(), count)
  )", make_arr({num(1), num(2), num(2), num(3), num(3)}), compareValues);

  // 4. a top level lambda calls itself directly (the name is a global, so no holder is needed)
  // NOTE: This is made possible because the lambda doesn't capture the global/top level variables so the the following lambda cannot capture itself resulting in "Variable Not Defined" since the decl [id] = expr() evalutes from right to left. First, we evaluate the expression and, then, store it into the runtime scope.
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl fact = lambda(n) {
      if (n < 2) {
        return 1
      }
      return n * fact(n - 1)
    }

    array(fact(0), fact(1), fact(5), fact(10))
  )", make_arr({num(1), num(1), num(120), num(3628800)}), compareValues);

  // 5. fibonacci, two recursive calls per frame
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl fib = lambda(n) {
      if (n < 2) {
        return n
      }
      return fib(n - 1) + fib(n - 2)
    }

    array(fib(0), fib(1), fib(2), fib(10), fib(15))
  )", make_arr({num(0), num(1), num(1), num(55), num(610)}), compareValues);

  // 6. mutual recursion between two top level lambdas; the first one is created before the second exists
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl is_even = lambda(n) {
      if (n < 1) {
        return 1
      }
      return is_odd(n - 1)
    }

    decl is_odd = lambda(n) {
      if (n < 1) {
        return 0
      }
      return is_even(n - 1)
    }

    array(is_even(0), is_even(1), is_even(10), is_even(7), is_odd(7))
  )", make_arr({num(1), num(0), num(1), num(0), num(1)}), compareValues);

  // 7. the global is declared after the lambda that reads it
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl f = lambda() {
      return later
    }

    decl later = 7

    f()
  )", makeNumber(7), compareValues);

  // 8. a local that shadows a global is captured: the later change of the global does not reach it
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 100

    decl make = lambda() {
      decl x = 1
      return lambda() {
        return x
      }
    }

    decl f = make()
    x = 200
    array(f(), x)
  )", make_arr({num(1), num(200)}), compareValues);

  // 9. a parameter that shadows a global is captured by the inner lambda
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl x = 100

    decl mk = lambda(x) {
      return lambda() {
        return x
      }
    }

    decl g = mk(5)
    x = 7
    array(g(), x)
  )", make_arr({num(5), num(7)}), compareValues);

  // 10. one lambda uses a captured local and a live global
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl g = 1

    decl mk = lambda(l) {
      return lambda() {
        return l * 100 + g
      }
    }

    decl f = mk(5)
    decl before = f()
    g = 2
    array(before, f())
  )", make_arr({num(501), num(502)}), compareValues);

  // 11. the global is read three lambdas deep, and a local is carried through the middle one
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl g = 10

    decl outer = lambda() {
      decl m = 1
      return lambda() {
        return lambda() {
          return m + g
        }
      }
    }

    decl mid = outer()
    decl inner = mid()
    decl before = inner()
    g = 20
    array(before, inner())
  )", make_arr({num(11), num(21)}), compareValues);

  // 12. a top level block variable is a local: captured, even though a global of that name is declared later
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl r = 0

    if (1) {
      decl x = 7
      r = lambda() {
        return x
      }
    }

    decl x = 100

    decl s = lambda() {
      return x
    }

    x = 200
    array(r(), s())
  )", make_arr({num(7), num(200)}), compareValues);

  // 13. top level while: a captured block variable per iteration and a live global shared by all
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl total = 0
    decl fs = array()
    decl i = 0

    while (i < 3) {
      decl x = i + 1
      fs.push(lambda() {
        total = total + x
        return total
      })
      i = i + 1
    }

    array(fs[0](), fs[1](), fs[2](), total)
  )", make_arr({num(1), num(3), num(6), num(6)}), compareValues);

  // 14. a catch parameter shadows a global; the lambda made after the catch sees the live global
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl e = 100
    decl f = 0

    try {
      throw 1
    } catch (e) {
      f = lambda() {
        return e
      }
    }

    decl g = lambda() {
      return e
    }

    e = 200
    array(f(), g())
  )", make_arr({num(1), num(200)}), compareValues);

  // 15. a global holding a function is replaced; a lambda that calls it uses the new one
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl h = lambda() {
      return 1
    }

    decl call = lambda() {
      return h()
    }

    decl r = array()
    r.push(call())

    h = lambda() {
      return 2
    }

    r.push(call())
    r
  )", make_arr({num(1), num(2)}), compareValues);

  // 16. a func and a lambda share a global that both change
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl n = 0

    func bump() {
      n = n + 1
    }

    decl twice = lambda() {
      bump()
      bump()
      return n
    }

    array(twice(), twice(), n)
  )", make_arr({num(2), num(4), num(4)}), compareValues);

  // 17. a lambda parameter named like a global lambda: the parameter wins inside, the global outside
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl f = lambda() {
      return 1
    }

    decl call = lambda(f) {
      return f()
    }

    array(call(lambda() {
      return 2
    }), f())
  )", make_arr({num(2), num(1)}), compareValues);

  // 18. a lambda made inside a func: the func's parameter is captured, the global stays live
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl base = 1000

    func mk(a) {
      return lambda() {
        return a + base
      }
    }

    decl f = mk(5)
    decl r = array()
    r.push(f())
    base = 2000
    r.push(f())
    r
  )", make_arr({num(1005), num(2005)}), compareValues);

  // 19. a caller's local of the same name does not matter to a lambda that reads the global
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl v = 1

    decl rd = lambda() {
      return v
    }

    func run() {
      decl v = 2
      return rd()
    }

    array(run(), v)
  )", make_arr({num(1), num(1)}), compareValues);

  // 20. a throw through a directly recursive top level lambda, a try at every level
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl go = lambda(n) {
      if (n < 1) {
        throw 0
      }
      try {
        go(n - 1)
      } catch (e) {
        throw e + 1
      }
    }

    decl r = 0

    try {
      go(20)
    } catch (e) {
      r = e
    }

    r
  )", makeNumber(20), compareValues);

  // 21. a global array shared by two lambdas, with a local array of the same name inside one of them
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl log = array()

    decl add = lambda(v) {
      log.push(v)
    }

    decl local_log = lambda() {
      decl log = array()
      add(1)
      log.push(2)
      return log
    }

    array(local_log(), log)
  )", make_arr({ make_arr({ num(2) }), make_arr({ num(1) }) }), compareValues);

  // 22. a factory creates recursive lambdas with a local base value and the global recursion name
  TEST_DECL_PROGRAM_AND_COMPARE(R"(
    decl add_to = lambda(base) {
      return lambda(n) {
        if (n < 1) {
          return base
        }
        return n + add_to(base)(n - 1)
      }
    }

    decl f = add_to(100)
    decl g = add_to(0)

    array(f(0), f(3), g(3))
  )", make_arr({num(100), num(106), num(6)}), compareValues);


}

  // TODO: DO THIS FOR THE REST OF THE TESTS
  #include "builtin_expressions.hpp"
  #include "branch_conditionals.hpp"


    /*
    // TODO: Move these somewhere else
    TEST_BLOCK("Heavier Tests") {

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl letters = "abcdefghij"
  decl out = array()
  decl i = 0

  while (i < letters.length()) {
    out.push(letters[i])

    decl ii = 0

    while (ii < letters.length()) {
      out.push(letters[i] + letters[ii])

      decl iii = 0

      while (iii < letters.length()) {
        out.push(letters[i] + letters[ii] + letters[iii])
        iii = iii + 1
      }

      ii = ii + 1
    }

    i = i + 1
  }

  array(out.size(), out[0], out[1], out[2], out[12], out[1109])
)", make_arr({num(1110), make_str("a"), make_str("aa"), make_str("aaa"),
              make_str("ab"), make_str("jjj")}), compareValues);

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl n = 0
  decl i = 0

  while (i < 300) {
    decl ii = 0

    while (ii < 300) {
      decl s = "ab" + "cd"
      n = n + s.length()
      ii = ii + 1
    }

    i = i + 1
  }

  n
)", makeNumber(360000), compareValues);


    }
    */



  #ifdef DECL_CYCLE_COLLECT
  // The unit tests for self referencing are non-standard since all the memory will always be cleaned up by the Cycle Collector
  // So it is unacceptable to keep it on for the standard reference counting (unit tests).
  TEST_BLOCK("Self Referencing | Memory Leak Problem") {

  // However, generally speaking, self referencing objects is considered a bad (programming) practice.
  // But is is a good practice at the same time for various use cases.
  // There are tradeoffs in Decl: for example, because there is no (periodic or of the like) cycle collector in Decl for the time being, the self-reference (circular) objects are just gonna keep hanging until the program exists and clears them all up.
  // However, this has been resolved by introducing CustomMemoryManagement::CycleCollectGuard. This feature is enabled manually and is turned off by default while Decl is in active development.
  // The huge downside of this implemention is the fact that your circular references will be alive through the entirety of the program - no matter the scope or frame. They will be cleaned up only after the entire program exists safely.


  // Self-Referencing | Cycle Collector
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl arr = array()

    arr.push(arr)
    arr.push(arr)
    arr.push(arr)

    arr.push(namespace())

  )", makeNull(), [](const Value&, const Value&) { return true; });



  // Self-Referencing | Cycle Collector?
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl n = namespace()

    n.nn = n

  )", makeNull(), [](const Value&, const Value&) { return true; });

  // Function Bind stored in nested structure and called
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl arr = array()

    arr.push(namespace())

    arr[0].fn = arr.push


  )", makeNull(), [](const Value&, const Value&) { return true; });

  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl arr = array()

    decl n = namespace()

    decl _bind = arr.push
    n.fn = arr.push

    n.fn(1)

    arr
  )", make_arr({num(1)}), compareValues);

  // Array + Namespace cross-referencing one another
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0)

    decl n = namespace()


    arr[0] = n; // n: c: 2

    n.arr = arr // arr: c: 2

    n.n = n // n: c: 3


  )", makeNull(), [](const Value&, const Value&) { return true; });

TEST_BLOCK("Cross References | No Collector") {

  // dense mesh: 50 namespaces, each with a self reference, links to two others,
  // a reference to the array that holds it, a reference to a shared hash table that
  // holds it, a bound method pointing back at its own link array, and a string.
  // The table also contains itself and the array.
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl nodes = array()
    decl index = hash_table()
    decl i = 0

    while (i < 50) {
      decl n = namespace()
      n.id = i
      n.me = n
      n.links = array()
      n.all = nodes
      n.index = index
      n.tag = "node" + "-" + "x"
      n.push_link = n.links.push

      nodes.push(n)
      index[i] = n
      i = i + 1
    }

    i = 0

    while (i < 50) {
      decl n = nodes[i]

      decl j = i + 1
      if (j == 50) {
        j = 0
      }
      n.push_link(nodes[j])

      j = i + 3
      if (j >= 50) {
        j = j - 50
      }
      n.push_link(nodes[j])

      i = i + 1
    }

    index["nodes"] = nodes
    index["self"] = index

    array(
      nodes[0].links[0].links[1].id,
      index[49].links[0].id,
      nodes[48].links[1].links[1].id,
      nodes[10].all[20].index[30].me.id,
      index["self"]["nodes"][7].tag
    )
  )", make_arr({num(4), num(0), num(4), num(30), make_str("node-x")}), compareValues);

}

TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
  func make() {
    decl t = hash_table()

    t["k" + "1"] = t
    t["k" + "2"] = array(t)
    t["k" + "3"] = "v" + "al"

    return 0
  }

  make()
  make()

  7
)", makeNumber(7), compareValues);

  // 22. a table that contains itself (collector test)
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl t = {1 : 1}

    t[2] = t

    t[2][2][2][1]
  )", makeNumber(1), compareValues);

// Circular-Reference Stress (Heavy) tests OK
// With the the objected nested 20000+, and 200000+ deep, we are facing heap and stack overflows since the destructors (~Value()) are invoked recurively based on the nested values (RAII clean up) problem.
// This issue was fixed for circular references with DeclAlloc (and with containers_blocks and blocks) but not for these ...
// Not sure how we handle that - for now.
TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
  decl head = namespace()
  decl cur = head
  decl i = 0

  while (i < 2000) {
    decl n = namespace()
    cur.next = n
    cur = n
    i = i + 1
  }

  head.n1 = head // Detach the ref count with self-reference so that the cycle collect is tested with no stack overflow.

  head = 0
  cur = 0

  7
)", makeNumber(7), compareValues);

// the same with nested arrays, 200,000 levels deep
TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
  decl a = array()
  decl i = 0

  while (i < 2000) {
    a = array(a)
    i = i + 1
  }

  a.push(a) // Detach the ref count with self-reference so that the cycle collect is tested with no stack overflow.

  a = 0

  7
)", makeNumber(7), compareValues);


/*
// RAII Stress (Heavy) tests OK
// With the the objected nested 20000+, and 200000+ deep, we are facing heap and stack overflows since the destructors (~Value()) are invoked recurively based on the nested values (RAII clean up) problem.
// This issue was fixed for circular references with DeclAlloc (and with containers_blocks and blocks) but not for these ...
// Not sure how we handle that - for now.
// Suggested workaround for the time being:
// ulimit -s 65536 // 65mbs or more
TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
  decl head = namespace()
  decl cur = head
  decl i = 0

  while (i < 20000) {
    decl n = namespace()
    cur.next = n
    cur = n
    i = i + 1
  }

  head = 0
  cur = 0

  7
)", makeNumber(7), compareValues);

// the same with nested arrays, 200,000 levels deep
TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
  decl a = array()
  decl i = 0

  while (i < 20000) {
    a = array(a)
    i = i + 1
  }

  a = 0

  7
)", makeNumber(7), compareValues);
*/

TEST_BLOCK("Lambdas | Circular") {

  /*
  // NOTE: Won't work due to the decl keyword declaring from right to left
  // Lambda Capturing itself and calling recursion
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(



    decl factorial = lambda (n) {
      return (n <= 1) ? 1 : n * factorial(n - 1);
    }

    factorial(5)
  )", makeNumber(120), compareValues);
  */

  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl arr = array(0)

    arr[0] = lambda (n) {
      return (n <= 1) ? 1 : n * arr[0](n - 1);
    }

    decl factorial = arr[0]

    factorial(5)
  )", makeNumber(120), compareValues);

  // A reference cycle through a lambda: o -> lambda -> o (collector test)
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl o = array()

    o.push(lambda() {
      return o
    })

    1
  )", makeNumber(1), compareValues);

  // The cycle is real: the lambda hands back the array that holds it
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl o = array(10)

    o.push(lambda() {
      return o
    })

    o[1]()[0]
  )", makeNumber(10), compareValues);

  // 2. the lambda reaches itself through a captured array holder
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl h = array(0)

    h[0] = lambda(n) {
      if (n < 2) {
        return n
      }
      return h[0](n - 1) + h[0](n - 2)
    }

    decl fib = h[0]

    array(fib(0), fib(1), fib(2), fib(10), h[0](12))
  )", make_arr({num(0), num(1), num(1), num(55), num(144)}), compareValues);


  // 3. mutual recursion through a shared holder
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl h = array(0, 0)

    h[0] = lambda(n) {
      if (n < 1) {
        return 1
      }
      return h[1](n - 1)
    }

    h[1] = lambda(n) {
      if (n < 1) {
        return 0
      }
      return h[0](n - 1)
    }

    array(h[0](0), h[0](1), h[0](10), h[0](7), h[1](7))
  )", make_arr({num(1), num(0), num(1), num(0), num(1)}), compareValues);


  // 4. a recursive lambda that returns nothing and fills an outer array
  // The Edge Case that a lambda loads the captured variable in order
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl out = array()
    decl h = array(0)

    h[0] = lambda(n) {
      if (n < 5) {
        out.push(n)
        h[0](n + 1)
      }
    }


    decl r = h[0](0)

    array(r, out)
  )", make_arr({makeNull(), make_arr({num(0), num(1), num(2), num(3), num(4)})}), compareValues);


  // 5. recursion with the work done after the call returns
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl out = array()
    decl h = array(0)

    h[0] = lambda(n) {
      if (n < 4) {
        h[0](n + 1)
        out.push(n)
      }
    }

    h[0](0)
    out
  )", make_arr({num(3), num(2), num(1), num(0)}), compareValues);


  // 6. a throw several frames deep unwinds all of them
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl h = array(0)

    h[0] = lambda(n) {
      if (n == 3) {
        throw n
      }
      return h[0](n + 1)
    }

    decl r = 0

    try {
      r = h[0](0)
    } catch (e) {
      r = e
    }

    r
  )", makeNumber(3), compareValues);


  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(

func create_class(i) {
  decl _class = namespace()

  _class.i = i
  _class.str = "AAAAAA" // make sure the string is cleand up in the circular structure
  
  _class.set_i = lambda(i) {
    _class.i = i
  }

  _class.get_i = lambda() {
    return _class.i
  }
  
  return _class
}


decl my_instance = create_class(2)

decl n = my_instance.get_i()

my_instance.set_i(10)

array(n, my_instance.get_i())
  )", make_arr({ num(2), num(10) }), compareValues);


  // 7. the same lambda is usable again after a throw went through it
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl h = array(0)

    h[0] = lambda(n) {
      if (n == 3) {
        throw n
      }
      if (n > 3) {
        return n
      }
      return h[0](n + 1)
    }

    decl r = array()

    try {
      h[0](0)
    } catch (e) {
      r.push(e)
    }

    r.push(h[0](4))
    r.push(h[0](10))
    r
  )", make_arr({num(3), num(4), num(10)}), compareValues);


  // 8. each factory call builds its own recursive lambda (a real cycle: holder -> lambda -> holder)
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    func make(k) {
      decl h = array(0)
      h[0] = lambda(n) {
        if (n < 1) {
          return k
        }
        return n + h[0](n - 1)
      }
      return h[0]
    }

    decl a = make(0)
    decl b = make(100)

    array(a(3), b(3), a(4), b(0))
  )", make_arr({num(6), num(106), num(10), num(100)}), compareValues);



  // 9. many recursive lambdas created and dropped (collector, no leaks)
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    func make(k) {
      decl h = array(0)
      h[0] = lambda(n) {
        if (n < 1) {
          return k
        }
        return h[0](n - 1)
      }
      return h[0]
    }

    decl total = 0
    decl i = 0

    while (i < 200) {
      decl f = make(i)
      total = total + f(5)
      i = i + 1
    }

    total
  )", makeNumber(19900), compareValues);



  // 11. deeper recursion (raise or lower this to match your frame limit)
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl h = array(0)

    h[0] = lambda(n) {
      if (n < 1) {
        return 0
      }
      return n + h[0](n - 1)
    }

    h[0](1000)
  )", makeNumber(500500), compareValues);

  // 20. a throw 50 frames deep, then the same lambda still works
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl h = array(0)

    h[0] = lambda(n) {
      if (n < 1) {
        throw "bottom"
      }
      return h[0](n - 1) + 1
    }

    decl r = array()

    try {
      h[0](50)
    } catch (e) {
      r.push(e)
    }

    try {
      h[0](3)
    } catch (e) {
      r.push(e)
    }

    h[0] = lambda(n) {
      if (n < 1) {
        return 0
      }
      return h[0](n - 1) + 1
    }

    r.push(h[0](50))
    r
  )", make_arr({make_str("bottom"), make_str("bottom"), num(50)}), compareValues);


  // 21. a try at every level of a recursion, each one rethrowing e + 1
  TEST_DECL_CIRCULAR_PROGRAM_AND_COMPARE(R"(
    decl h = array(0)

    h[0] = lambda(n) {
      if (n < 1) {
        throw 0
      }
      try {
        h[0](n - 1)
      } catch (e) {
        throw e + 1
      }
    }

    decl r = 0

    try {
      h[0](20)
    } catch (e) {
      r = e
    }

    r
  )", makeNumber(20), compareValues);

  }

}

#endif


    std::cout << std::to_string(tests_passed) + " Tests Passed." << std::endl;


    return 0;
}
