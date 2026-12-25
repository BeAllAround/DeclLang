#include <fstream>
#include <string>
#include <sstream>
#include <stdexcept>

#include <iostream>
#include <string>
#include <vector>

#include <cassert>

#define DECL_COMPILER_VERBOSE

#define DECL_LOG_INFO


#define DECL_BYTE_CODE_EVAL_DEBUGGING_ENABLED_

// #define DECL_DEBUGGING_OVERRIDE


// #define DECL_ENABLE_LARGE_STACKS

// #define DECL_CALL_STACK_DEPTH 1000000
//

#define DECL_CYCLE_COLLECT

#include <decl/lib/ByteCodeEval.hpp>

#ifdef DECL_CYCLE_COLLECT
// Example Usage | Cycle Collector for circular references for the Reference Counting Implementation
static CustomMemoryManagement::CycleCollectGuard collect_guard;
#endif

using namespace ByteCodeEval;


/*
// NOTE: Moved into decl/lib/ByteCodeEval.hpp
#define COMPILE_ERROR(msg) _Pragma(#msg)
#define TRIGGER_ERROR() _Pragma("GCC error \"_DECL_BYTE_CODE_EVAL_DEBUGGING_ENABLED MUST BE DEFINED FOR DEVELOPMENT TESTING\"")


#ifndef DECL_BYTE_CODE_EVAL_DEBUGGING_ENABLED_
TRIGGER_ERROR();
#endif
*/


void displayByteCode(ProgramSegment& program_segment) {

  for(auto start = program_segment.begin(); start != program_segment.end(); start++) {
    const std::string& section_name = start->first;
    ByteCodeBuffer& bytecode = start->second.bytecode;

    std::cout << "section ." << section_name << std::endl;
    for(auto instruction = bytecode.begin(); instruction != bytecode.end(); instruction++) {
      std::cout << instruction->to_string_readable() << std::endl;
    }

  }

}


void runProgram(const std::string& source_code, int argc, char **argv) {
    /* SETTING UP CONTEXT */                                                  
    UniquePtr<Context> shrd_context = makeUniqueContext();
    Context* context = obj_cast<Context*>(shrd_context.get());

    setUpContext(context);
    setUpBuilts(context);
    setUpSysArguments(context, argc, argv);
                                                                              
    /* SETTING UP AST PARSER AND ERROR HANDLING */                            
    AstGenerator ast_generator;                                               
    NodeParser node_parser;                                                   
                                                                              
    ast_generator.set_source(source_code.c_str());
    ast_generator.attach_context(context);
                                                                              
    assertm("Block Stack Empty", ast_generator.block_stack.size() == 0);      
    SmartASTNode ast_root = ast_generator.parse();                            
    assertm("Block Stack Cleared", ast_generator.block_stack.size() == 0);    

    const auto& errors = ast_generator.get_syntax_errors();                   

    if (errors.size() != 0) {
      Logger::info("----------START ERROR----------");
    }                                                                         

    for (size_t i = 0; i < errors.size(); i++) {
      const SyntaxError& syntax_error = errors[i];
      Logger::info(syntax_error.get_error());
    }

    if (errors.size() != 0) {
      Logger::info("----------END ERROR----------");
    }
    std::string result = node_parser.node_to_string(ast_root);
    Logger::info(result);
    assertm("Must NOT Contain Errors", errors.size() == 0);

    /* SETTING UP BYTECODE GENERATOR */
    Generator bytecode_generator = Generator();
    std::string err_message;

    bytecode_generator.attach_context(context);



    assertm("Program Segment MUST be main",
            bytecode_generator.current_program_segment == "main");

    bytecode_generator.generateProgram(ast_root);

    assertm("Following bytecode generation, program Segment MUST be main",
            bytecode_generator.current_program_segment == "main");

    ProgramSegment& program_segment = bytecode_generator.program_segment;
    displayByteCode(program_segment);

    /* SETTING UP VIRTUAL MACHINE */
    ByteCodeVM virtual_machine;
    virtual_machine.attach_context(context);

    assertm("Program_segment MUST NOT BE EMPTY",
            program_segment.size() != 0);

    virtual_machine.set_up_main_section(&program_segment["main"]);

    virtual_machine.set_up_other_sections(program_segment);

    assertm("Program VM Stack MUST be 1 - main_section",
            virtual_machine.vm_stack.size() == 1);

    assertm("Program Stack MUST be 1 - MAIN (TOP-LEVEL) Program",
            virtual_machine.scope_stack.size() == 1);

    assertm("Main Program Stack Machine Empty",
            virtual_machine.vm_stack.back().stack_machine.size() == 0);

    virtual_machine.execute();

    if(!virtual_machine.is_thrown) {

      assertm("Following execution, program VM Stack MUST be 1", 
            virtual_machine.vm_stack.size() == 1);

      VMFrame& current_vmframe = virtual_machine.vm_stack.back();

      assertm("Following execution, MAIN Program Stack Machine MUST be empty and current bytecode position must match the end of the bytecode section",
            current_vmframe.stack_machine.size() == 0
      );

      assertm("Following execution, MAIN Program Stack Machine MUST be empty and current bytecode position must match the end of the bytecode section",
            current_vmframe.current_bytecode_pos == current_vmframe.get_end_of_bytecode()
      );

      assertm("Following execution, MAIN Program Scope MUST be 1",
            virtual_machine.scope_stack.size() == 1 &&
            virtual_machine.scope_stack.back().scope_whence == RuntimeScopeWhence::TOP_LEVEL);

      virtual_machine.clear_main_program();
    } else {
        std::cout << "Your program threw an exception." << std::endl;
        // TODO: Print out the stack trace
        assertm("Virtual Machine must throw",
            virtual_machine.is_thrown == true 
        );
        assertm("Following the thrown value, The VM Stack MUST be 0",
              virtual_machine.vm_stack.size() == 0);
        assertm("Following the thrown value, MAIN Program Scope MUST be 0", /* even the main (top-level must be cleared)*/
              virtual_machine.scope_stack.size() == 0);
    }

    /*
    TODO: If debug flags are on
    std::cout << "Interpreter Output: ";
    printValueLn(std::cout, virtual_machine.last_main_value); 
    */

}


std::string read_file(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("Failed to open file: " + path);

    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}



int main(int argc, char **argv) {

  if(argc < 2) {
    std::cout << "Program File Location required." << std::endl;
    return 1;
  }

  const char* program_file_name = argv[1];

  try {
    std::string content01 = read_file(program_file_name);

    runProgram(content01, argc, argv);

  } catch (const std::exception& e) {
    std::cout << "Decl.cpp caught std::exception." << std::endl;
    std::cerr << e.what() << '\n';
  }

  return 0;
}
