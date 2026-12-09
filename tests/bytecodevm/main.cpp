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



int main() {
    TEST_BLOCK("ByteCodeEval | VMEval OK")
    {
      // START: SETTING UP CONTEXT
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context* context = obj_cast<Context*>(shrd_context.get()); 
      setUpContext(context);
      setUpBuilts(context);
      // END: SETTING UP CONTEXT

      // START: SETTING UP AST PARSER AND ERROR HANDLING
      AstGenerator ast_generator;
      NodeParser node_parser;

      // const std::string &source_code = R"(1 * 2 + 3 * 6 + d)";
      const std::string &source_code = R"(
        func func1(a, b) {
          return a + b
        }

        3 * 5 + 3 * 6


        func1(1, 3)

        func1(2+3, 4+8*10)

      )";

      ast_generator.set_source(source_code.c_str());
      ast_generator.attach_context(context);

      assertm("Block Stack Empty", ast_generator.block_stack.size() == 0);
      SmartASTNode ast_root = ast_generator.parse();
      assertm("Block Stack Clearned", ast_generator.block_stack.size() == 0);

      const auto& errors = ast_generator.get_syntax_errors();

      if(errors.size() != 0) { Logger::info("----------START ERROR----------"); }
      for (size_t i = 0; i < errors.size(); i++) {                                                              
        const SyntaxError &syntax_error = errors[i];
        Logger::info(syntax_error.get_error());
      }
      if(errors.size() != 0) { Logger::info("----------END ERROR----------"); }


      std::string result = node_parser.node_to_string(ast_root);
      Logger::info(result); // Show/Display the invalid tree for further analysis

      assertm("Must NOT Contain Errors", errors.size() == 0); 

      // END: SETTING UP AST PARSER AND ERROR HANDLING

      // START: SETTING UP ByteCodeGenerator
      Generator bytecode_generator = Generator();

      // END: SETTING UP ByteCodeGenerartor

      std::string err_message;


      assertm("Program Segment MUST be zero", bytecode_generator.current_program_segment == 0);
      ByteCodeEntry output = bytecode_generator.generateProgram(ast_root);
      assertm("Following the bytecode generation, the program Segment MUST assert to zero", bytecode_generator.current_program_segment == 0);

      // std::vector<Instruction>& bytecode = bytecode_generator.bytecode;



      ProgramSegment& program_segment = bytecode_generator.program_segment;

      for(auto start = program_segment.begin(); start != program_segment.end(); start++) {
        const std::string& section_name = start->section_name;
        ByteCodeBuffer& bytecode = start->bytecode;

        std::cout << "section ." << section_name << std::endl;

        for(auto instruction = bytecode.begin(); instruction != bytecode.end(); instruction++) {
          std::cout << instruction->to_string_readable(&node_parser) << std::endl;
        }

      }

      ByteCodeVM virtual_machine;

      virtual_machine.set_main_section(
        &program_segment[0]
      );

      for(size_t i = 1; i < program_segment.size(); i++) {
        virtual_machine.define_function_section(
          &program_segment[i]
        );
      }


      assertm("Program VM Stack MUST be 1 - main_section", 
                virtual_machine.vm_stack.size() == 1);


      assertm("Main Program Stack Machine Empty", 
                virtual_machine.vm_stack.back().stack_machine.size() == 0);

      virtual_machine.execute();

      // virtual_machine.clear_main_program();

      assertm("Following the bytecode execution, program VM Stack MUST be 1 - main_section", 
                virtual_machine.vm_stack.size() == 1);
      assertm("Following the bytecode execution, the main Program Stack Machine MUST Empty", 
                virtual_machine.vm_stack.back().stack_machine.size() == 0);
      assertm("Following the bytecode execution, the main Program Scope MUST 1 - main_section", 
                virtual_machine.scope_stack.size() == 1 &&
                virtual_machine.scope_stack.back().scope_whence == RuntimeScopeWhence::TOP_LEVEL
              );

      virtual_machine.clear_main_program();

      printValueLn(std::cout, virtual_machine.last_main_value);




    }

    return 0;
}
