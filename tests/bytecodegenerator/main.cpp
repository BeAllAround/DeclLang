#include <iostream>
#include <string>
#include <vector>

#include <cassert>

#define DECL_COMPILER_VERBOSE

#define DECL_LOG_INFO


#define DECL_API_IGNORE_UNINIT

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
/*
      1 * 2 + 3 * 6 + d

      func func1() {
        1 + 1
      }

      func func2() {
        return 1 + 3;
      }

      a + b;

      a = b + a;

      decl b1 = 1 * 18 * 10;


      b == a;

      if(c == c) {
        1 + 1
      }
*/
/*
        1 + 1


        func a() {
          1 + 3 + 3
          return 0
        }


        func b() {
          4 + 5 + 6
          return 0;
        }


        2 + 2
*/

/*


        2 + 2

        decl dd = 1

        decl dd1 = 2

        decl dd2 = 2

        lambda (a, b) {
          lambda(b, d) {
            b + d + dd + dd1 + dd2
          }
          return a + b
        }
        
        1 + 1

*/

/*

        decl d = 1

        func func() {
          decl d = 2

          lambda() {
            lambda() {
              d
              return array()
            }
          }

        }
*/

      // const std::string &source_code = R"(1 * 2 + 3 * 6 + d)";
      const std::string &source_code = R"(


        // d = aa && bb

        // a.b

        // a / b

        // a != b

        // "str"



        // decl c1 = a, b

        // a, b, c

        // decl cc = a, b, c, d


        // true

        // null

        // false

        // !true


        // 1 ? 2 : 3

        // 1 ? 2 : 3 ? 4 : 5

        // 1 && 2

        // 1 || 2


        // {1: 2, "A": 1, 2+2: 43}

        // if(1) {

        // } else if(1) {
        // } else {
        // }

        // decl s = 0

        // s += 1

        [1, 2, 3, array(0)]


        lambda() {
          1 + 1
        }

      )";

      // a.b.c = c = 1
      // a || b
      // a && b
      // a && b && c
      // a || b || c
      // b && c || d && a
      // a || b || c || d
      // a && b && c && d && c || a
      // TODO: Nested-If unit test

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

      bytecode_generator.attach_context(context);

      // END: SETTING UP ByteCodeGenerartor

      std::string err_message;


      assertm("Program Segment MUST be main", bytecode_generator.current_program_segment == "main");
      ByteCodeEntry output = bytecode_generator.generateProgram(ast_root);
      assertm("Following the bytecode generation, the program Segment MUST assert to main upon the generation",
           bytecode_generator.current_program_segment == "main");

      // std::vector<Instruction>& bytecode = bytecode_generator.bytecode;



      ProgramSegment& program_segment = bytecode_generator.program_segment;

      for(auto start = program_segment.begin(); start != program_segment.end(); start++) {
        const std::string& section_name = start->first;
        ByteCodeBuffer& bytecode = start->second.bytecode;

        std::cout << "section ." << section_name << std::endl;

        size_t i = 0;
        for(auto instruction = bytecode.begin(); instruction != bytecode.end(); instruction++) {
          std::cout << instruction->to_string_readable() << std::endl;

          assertm(
            "Offset must be index based in order",
            instruction->offset == i
          );

          i++;
        }

      }

    }

    return 0;
}
