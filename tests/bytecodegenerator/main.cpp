#include <iostream>
#include <string>
#include <vector>

#include <cassert>

#define DECL_COMPILER_VERBOSE

#define DECL_LOG_INFO

// #define VALUE_SAFETY_CHECK

#define _DECL_API_IGNORE_UNINIT

#include <decl/lib/ByteCodeGenerator.hpp>


using namespace ByteCodeGenerator;



int main() {
    TEST_BLOCK("ByteCodeGenerator | Generator OK")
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

      const std::string &source_code = R"(1 * 2 + 3 * 6 + d)";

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

      ByteCodeEntry output = bytecode_generator.generateProgram(ast_root);

      // std::vector<Instruction>& bytecode = bytecode_generator.bytecode;


      for(auto start = bytecode_generator.getByteCode(); start != bytecode_generator.getEndOfByteCode(); start++) {
        std::cout << start->to_string_readable(&node_parser) << std::endl;
      }

    }

    return 0;
}
