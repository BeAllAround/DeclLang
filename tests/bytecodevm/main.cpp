#include <iostream>
#include <string>
#include <vector>

#include <cassert>

#define DECL_COMPILER_VERBOSE

#define DECL_LOG_INFO

// #define VALUE_SAFETY_CHECK

#define _DECL_API_IGNORE_UNINIT

#define _DECL_BYTE_CODE_EVAL_DEBUGGING_ENABLED

#include <decl/lib/ByteCodeEval.hpp>


using namespace ByteCodeEval;


#define COMPILE_ERROR(msg) _Pragma(#msg)
#define TRIGGER_ERROR() _Pragma("GCC error \"_DECL_BYTE_CODE_EVAL_DEBUGGING_ENABLED MUST BE DEFINED FOR UNIT TESTING\"")


#ifndef _DECL_BYTE_CODE_EVAL_DEBUGGING_ENABLED
TRIGGER_ERROR();
#endif


void displayByteCode(ProgramSegment& program_segment) {

  for(auto start = program_segment.begin(); start != program_segment.end(); start++) {
    const std::string& section_name = start->section_name;
    ByteCodeBuffer& bytecode = start->bytecode;
    
    std::cout << "section ." << section_name << std::endl;
    for(auto instruction = bytecode.begin(); instruction != bytecode.end(); instruction++) {
      std::cout << instruction->to_string_readable() << std::endl;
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

    if(left.type == ValueType::Namespace) {
        ObjNamespace* namespace_a =  obj_cast<ObjNamespace*>(left.obj.get_ptr());
        ObjNamespace* namespace_b =  obj_cast<ObjNamespace*>(right.obj.get_ptr());

        return namespace_a == namespace_b;
    }

    if(left.type == ValueType::Function) {
        ObjFunction* function_a = left.func;
        ObjFunction* function_b = right.func;

        return function_a == function_b;
    }

    return left.type == right.type;
}


#define TEST_DECL_PROGRAM_AND_COMPARE(SOURCE_CODE, VALUE, COMPARE_EXPR) ({ \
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
                                                                              \
    Value value_to_cmp = (VALUE);                                             \
                                                                              \
    assertm("Program Segment MUST be zero",                                   \
            bytecode_generator.current_program_segment == 0);                \
                                                                              \
    bytecode_generator.generateProgram(ast_root);                             \
                                                                              \
    assertm("Following bytecode generation, program Segment MUST be zero",    \
            bytecode_generator.current_program_segment == 0);                \
                                                                              \
    ProgramSegment& program_segment = bytecode_generator.program_segment;    \
    displayByteCode(program_segment);                                         \
                                                                              \
    /* SETTING UP VIRTUAL MACHINE */                                          \
    ByteCodeVM virtual_machine;                                               \
                                                                              \
    assertm("Program_segment MUST NOT BE EMPTY",                              \
            program_segment.size() != 0);                                     \
                                                                              \
    virtual_machine.set_up_main_section(&program_segment[0]);                 \
                                                                              \
    virtual_machine.set_up_function_sections(program_segment);                \
                                                                              \
    assertm("Program VM Stack MUST be 1 - main_section",                      \
            virtual_machine.vm_stack.size() == 1);                            \
                                                                              \
    assertm("Main Program Stack Machine Empty",                               \
            virtual_machine.vm_stack.back().stack_machine.size() == 0);       \
                                                                              \
    virtual_machine.execute();                                                \
                                                                              \
    assertm("Following execution, program VM Stack MUST be 1",                \
            virtual_machine.vm_stack.size() == 1);                            \
    VMFrame& current_vmframe = virtual_machine.vm_stack.back();                              \
                                                                              \
    assertm("Following execution, MAIN Program Stack Machine MUST be empty and current bytecode position must match the end of the bytecode section",  \
            current_vmframe.stack_machine.size() == 0 && \
            current_vmframe.current_bytecode_pos == current_vmframe.get_end_of_bytecode()              \
          );                                                                  \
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
                                                                              \
    assertm(                                                                  \
        "Ouput Matches",                                                      \
        (COMPARE_EXPR)(virtual_machine.last_main_value, value_to_cmp)         \
    );                                                                        \
}()); \
})

int main() {
    TEST_BLOCK("ByteCodeEval | VMEval OK")
    {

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

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl c = 2;

        c = 3 + 2
      )", makeNumber(5), compareValues);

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

  a + b + c
)", makeNumber(3), compareValues);

TEST_DECL_PROGRAM_AND_COMPARE(R"(
  decl a = 0;
  decl b = 0;

  if ((a = 1) && 0) {
    b = 10
  }

  if (a == 1 || (b = 20)) {
    b = b + 1
  }

  a + b
)", makeNumber(2), compareValues);   // a=1, the (b=20) is skipped, then b becomes 1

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

  x + y + z
)", makeNumber(8), compareValues);   // y=5, z=3, the (z=9) skipped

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

  p + q + r + s
)", makeNumber(5), compareValues);   // p=0, q=0, r=1, s=4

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

  a + b + c
)", makeNumber(4), compareValues);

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

  x + y
)", makeNumber(31), compareValues);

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

  x + y
)", makeNumber(18), compareValues);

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

          a + b + c
        )", makeNumber(0), compareValues);

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl a = 0;
        decl b = 0;

        (1 && (a = 5)) || (b = 7);
        a + b
      )", makeNumber(5), compareValues);

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl a = 0;
        decl b = 0;

        (0 && (a = 5)) || (b = 7);
        a + b
      )", makeNumber(7), compareValues);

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

        a + b + c
      )", makeNumber(6), compareValues);          // a=1, b=2, c=3

      // ---------- Longer nested expression with side effects ----------

      TEST_DECL_PROGRAM_AND_COMPARE(R"(
        decl p = 0;
        decl q = 0;
        decl r = 0;
        decl s = 0;

        (1 && (p = 1) && 0) || (q = 2) || (r = 3) && (s = 4);

        p + q + r + s
      )", makeNumber(3), compareValues);          // p=1, q=2, r=0, s=0

      }

      TEST_BLOCK("While Loop OK") {

        TEST_DECL_PROGRAM_AND_COMPARE(R"(
          decl i = 0;

          while (i <= 10) {
            i = i + 1;
          }

          i
        )", makeNumber(11), compareValues);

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

    }

    return 0;
}
