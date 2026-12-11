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


void displayByteCode(ProgramSegment& program_segment, NodeParser* node_parser_ptr) {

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
    ByteCodeEntry output = bytecode_generator.generateProgram(ast_root);     \
                                                                              \
    assertm("Following bytecode generation, program Segment MUST be zero",    \
            bytecode_generator.current_program_segment == 0);                \
                                                                              \
    ProgramSegment& program_segment = bytecode_generator.program_segment;    \
    displayByteCode(program_segment, &node_parser);                           \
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


    }

    return 0;
}
