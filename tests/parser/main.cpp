#include <iostream>
#include <string>
#include <vector>

#include <cassert>

#include <chrono>

#define DECL_COMPILER_VERBOSE

#define DECL_LOG_INFO

#define DECL_API_IGNORE_UNINIT

#define DECL_CYCLE_COLLECT

#include <decl/lib/Utility.hpp>

#include <decl/lib/AstParser.hpp>


#ifdef DECL_CYCLE_COLLECT
// Example Usage | Cycle Collector for circular references for the Reference Counting Implementation
static DeclAPI::CustomMemoryManagement::CycleCollectGuard collect_guard;
#endif


using namespace AstParser;


// TODO: Maybe a function? BUT THIS IS, BY FAR, MORE EFFECTIVE AS WE GET THE EXACT LINE IN THE CASE OF THE FAILED ASSERTION AFTER THE MACRO GETS REPLACED
#define BASIC_AST_TEST(_source, _ast_output) ({                  \
  /* START: SETTING UP CONTEXT */                                 \
  UniquePtr<Context> shrd_context = makeUniqueContext();          \
  Context* main_context = obj_cast<Context*>(shrd_context.get()); \
  setUpContext(main_context);                                    \
   /* END: SETTING UP CONTEXT */                                 \
                                                                 \
  /* START: SETTING UP AST PARSER AND ERROR HANDLING */          \
  AstGenerator ast_generator;                                    \
  NodeParser node_parser;                                        \
  const std::string &source_code = (_source);                    \
  const std::string ast_output = strip_white_space(_ast_output); \
  ast_generator.set_source(source_code.c_str());                 \
  ast_generator.attach_context(main_context);                    \
  assertm("Block Stack Empty", ast_generator.block_stack.size() == 0);               \
  SmartASTNode ast_root = ast_generator.parse();                \
  assertm("Block Stack Clearned", ast_generator.block_stack.size() == 0);               \
  const auto &errors = ast_generator.get_syntax_errors();        \
  if(errors.size() != 0) { Logger::info("----------START ERROR----------"); } \
  for (size_t i = 0; i < errors.size(); i++)                     \
  {                                                              \
    const SyntaxError &syntax_error = errors[i];                 \
    Logger::info(syntax_error.get_error());                      \
  }                                                              \
  if(errors.size() != 0) { Logger::info("----------END ERROR----------"); } \
  std::string result = node_parser.node_to_string(ast_root);     \
  Logger::info(result);                                          \
  result = strip_white_space(result);                            \
  assertm("Must NOT Contain Errors", errors.size() == 0);        \
  /* END: SETTING UP AST PARSER AND ERROR HANDLING */            \
  assertm("AST Structure MUST MATCH", result == ast_output);     \
})

// No strip white space here for the unit testing of parsing the strings
#define BASIC_AST_TEST_STR(_source, _ast_output) ({                  \
  /* START: SETTING UP CONTEXT */                                 \
  UniquePtr<Context> shrd_context = makeUniqueContext();          \
  Context* main_context = obj_cast<Context*>(shrd_context.get()); \
  setUpContext(main_context);                                    \
   /* END: SETTING UP CONTEXT */                                 \
                                                                 \
  /* START: SETTING UP AST PARSER AND ERROR HANDLING */          \
  AstGenerator ast_generator;                                    \
  NodeParser node_parser;                                        \
  const std::string &source_code = (_source);                    \
  const std::string ast_output = _ast_output; \
  ast_generator.set_source(source_code.c_str());                 \
  ast_generator.attach_context(main_context);                    \
  assertm("Block Stack Empty", ast_generator.block_stack.size() == 0);               \
  SmartASTNode ast_root = ast_generator.parse();                \
  assertm("Block Stack Clearned", ast_generator.block_stack.size() == 0);               \
  const auto &errors = ast_generator.get_syntax_errors();        \
  if(errors.size() != 0) { Logger::info("----------START ERROR----------"); } \
  for (size_t i = 0; i < errors.size(); i++)                     \
  {                                                              \
    const SyntaxError &syntax_error = errors[i];                 \
    Logger::info(syntax_error.get_error());                      \
  }                                                              \
  if(errors.size() != 0) { Logger::info("----------END ERROR----------"); } \
  std::string result = node_parser.node_to_string(ast_root);     \
  Logger::info(result);                                          \
  assertm("Must NOT Contain Errors", errors.size() == 0);        \
  /* END: SETTING UP AST PARSER AND ERROR HANDLING */            \
  assertm("AST Structure MUST MATCH", result == ast_output);     \
})

#define BASIC_AST_EXP_TEST(_source, _ast_output) ({              \
  UniquePtr<Context> shrd_context = makeUniqueContext();                   \
  Context* main_context = obj_cast<Context*>(shrd_context.get()); \
  setUpContext(main_context);                                    \
  AstGenerator ast_generator;                                    \
  NodeParser node_parser;                                        \
  const std::string &source_code = (_source);                    \
  const std::string ast_output = strip_white_space(_ast_output); \
  ast_generator.set_source(source_code.c_str());                 \
  ast_generator.attach_context(main_context);                    \
  SmartASTNode ast_root = ast_generator.parse_expression();     \
  const auto &errors = ast_generator.get_syntax_errors();        \
  if(errors.size() != 0) { Logger::info("----------START ERROR----------"); } \
  for (size_t i = 0; i < errors.size(); i++)                     \
  {                                                              \
    const SyntaxError &syntax_error = errors[i];                 \
    Logger::info(syntax_error.get_error());                      \
  }                                                              \
  if(errors.size() != 0) { Logger::info("----------END ERROR----------"); } \
  std::string result = node_parser.node_to_string(ast_root);     \
  Logger::info(result);                                          \
  result = strip_white_space(result);                            \
  assertm("Must NOT Contain Errors", errors.size() == 0);        \
  assertm("AST Structure MUST MATCH", result == ast_output);     \
})

int main() {

  TEST_SECTION("Basic Tests")
  {

    TEST_BLOCK("SmartASTNode | NodeParser Basic Test")
    {
      SmartASTNode node = make_node<NodeMultiply>(
        Token(
          "+",
          TokenType::OP_MULTIPLY,
          1,
          1
        )
      );

      SmartASTNode node01 = make_node<NodeId>(
        Token(
          "a01",
          TokenType::CONST_IDENF,
          1,
          1
        )
      );

      node_cast<NodeId*>(node01.get())->set_symbol_ref(1);

      NodeParser node_parser0;

      std::string node_result0 = node_parser0.node_to_string(node01);

      Logger::info(node_result0);
    }

    TEST_BLOCK("SmartASTNode | Basic Arithmetic Expression Test")
    {
      // Construct AST for expression: a * b
      SmartASTNode multiply_node = make_node<NodeMultiply>(
        Token(
          "+",
          TokenType::OP_MULTIPLY,
          1,
          1
        )
      );

      SmartASTNode left_node = make_node<NodeId>(
        Token(
          "a",
          TokenType::CONST_IDENF,
          1,
          1
        )
      );
      SmartASTNode right_node = make_node<NodeId>(
        Token(
          "b",
          TokenType::CONST_IDENF,
          1,
          1
        )
      );

      node_cast<NodeId*>(left_node.get())->set_symbol_ref(1);
      node_cast<NodeId*>(right_node.get())->set_symbol_ref(2);

      node_cast<NodeMultiply *>(multiply_node.get())->insert_left(std::move(left_node));
      node_cast<NodeMultiply *>(multiply_node.get())->insert_right(std::move(right_node));

      NodeParser node_parser;

      std::string result = node_parser.node_to_string(multiply_node);

      Logger::info(result);
    }

    TEST_BLOCK("SmartASTNode | Nested Arithmetic Expression Test")
    {
      // Construct AST for expression: (a * b) * c
      SmartASTNode multiply_node_outer = make_node<NodeMultiply>(
        Token(
          "+",
          TokenType::OP_MULTIPLY,
          1,
          1
        )
      );

      SmartASTNode multiply_node_inner = make_node<NodeMultiply>(
        Token(
          "+",
          TokenType::OP_MULTIPLY,
          1,
          1
        )
      );
      SmartASTNode right_node = make_node<NodeId>(
        Token(
          "c",
          TokenType::CONST_IDENF,
          1,
          1
        )
      );

      SmartASTNode left_inner_node = make_node<NodeId>(
        Token(
          "a",
          TokenType::CONST_IDENF,
          1,
          1
        )
      );
      SmartASTNode right_inner_node = make_node<NodeId>(
        Token(
          "b",
          TokenType::CONST_IDENF,
          1,
          1
        )
      );

      node_cast<NodeId*>(right_node.get())->set_symbol_ref(1);
      node_cast<NodeId*>(left_inner_node.get())->set_symbol_ref(2);
      node_cast<NodeId*>(right_inner_node.get())->set_symbol_ref(3);

      node_cast<NodeMultiply *>(multiply_node_inner.get())->insert_left(std::move(left_inner_node));
      node_cast<NodeMultiply *>(multiply_node_inner.get())->insert_right(std::move(right_inner_node));

      node_cast<NodeMultiply *>(multiply_node_outer.get())->insert_left(std::move(multiply_node_inner));
      node_cast<NodeMultiply *>(multiply_node_outer.get())->insert_right(std::move(right_node));

      NodeParser node_parser;

      std::string result = node_parser.node_to_string(multiply_node_outer);

      Logger::info(result);
    }

    TEST_BLOCK("AstGenerator Basics Test")
    {
      BASIC_AST_TEST(
        "a * b * c",
        R"(
Block=[
  Multiply(
    left=Multiply(
      left=Id(value="a"), 
      right=Id(value="b")
    ), 
    right=Id(value="c")
  )
]
        )"
      );

      TEST_BLOCK("Happy SUBTRACTION")
      {
        BASIC_AST_TEST(
            "1 - 3 - 4",
            R"(
Block=[
  Subtract(
    left=Subtract(
      left=Num(value="1"), 
      right=Num(value="3")
    ), 
    right=Num(value="4")
  )
]
        )");
      }





    }

    TEST_BLOCK("AstGenerator Errors #0") {

      std::string source_code = "1 + 2 + 3)";

      AstGenerator ast_generator;

      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context* main_context = obj_cast<Context*>(shrd_context.get());
      setUpContext(main_context); 

      ast_generator.attach_context(main_context);
      ast_generator.set_source(source_code.c_str());

      SmartASTNode ast_root = ast_generator.parse();

      const auto& errors = ast_generator.get_syntax_errors();
      assertm("Must Contain Errors", errors.size() > 0);

      for(size_t i = 0; i < errors.size(); i++) {

        const SyntaxError& syntax_error = errors[i];

        Logger::info(syntax_error.get_error());

      }

    }

    TEST_BLOCK("AstGenerator Errors #1") {

      std::string source_code = "(1 + 2 + 3) * 10";

      AstGenerator ast_generator;
      NodeParser node_parser;

      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context* main_context = obj_cast<Context*>(shrd_context.get());
      setUpContext(main_context); 

      ast_generator.attach_context(main_context);
      ast_generator.set_source(source_code.c_str());

      SmartASTNode ast_root = ast_generator.parse();

      const auto& errors = ast_generator.get_syntax_errors();

      assertm("Must NOT Contain Errors", errors.size() == 0);

      std::string result = node_parser.node_to_string(ast_root);

      Logger::info(result);

    }


    TEST_BLOCK("Happy Tests") {
      const std::string source_arr[] = {
        // No code passes
        R"(






        )",

      };

      BASIC_AST_TEST(
        R"()",

         R"(
         Block=[]
        )"
      );

      BASIC_AST_TEST(
        R"(
        
        
        
        
        
        
        
        
        )",

         R"(
         Block=[]
        )"
      );

      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context* main_context = obj_cast<Context*>(shrd_context.get());
      setUpContext(main_context);
      for(size_t i = 0; i < get_arr_size(source_arr); i++) {
        AstGenerator ast_generator;
        NodeParser node_parser;

        ast_generator.attach_context(main_context);

        const std::string& source_code = source_arr[i];

        ast_generator.set_source(source_code.c_str());

        SmartASTNode ast_root = ast_generator.parse();

        const auto &errors = ast_generator.get_syntax_errors();
        
        for(size_t i = 0; i < errors.size(); i++) {
          const SyntaxError& syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        assertm("Must NOT Contain Errors", errors.size() == 0);

      }

    }

    TEST_BLOCK("Basic Arithmetics") {

      const std::string source_arr[][2] = {
          {
            R"(
              3 * 10;
            )",
            R"(
              Block=[
                Multiply(
                  left=Num(value="3"), 
                  right=Num(value="10") 
                )
              ]
            )",
          },

          {
            R"(
              1 + 3 + 10;
            )",
            R"(
              Block=[
                Add(
                  left=Add(
                    left=Num(value="1"), 
                    right=Num(value="3")
                  ), 
                  right=Num(value="10")
                )
              ]
            )",
          },

          {
            R"(
              1 + 3 + 10 * 10;
            )",
            R"(
              Block=[
                Add(
                  left=Add(
                    left=Num(value="1"), 
                    right=Num(value="3")
                  ), 
                  right=Multiply(
                    left=Num(value="10"), 
                    right=Num(value="10")
                  )
                )
              ]
            )",
          },


          {
            R"(
              10 / 10 + 1;
            )",
            R"(
              Block=[
                Add(
                  left=Divide(
                    left=Num(value="10"), 
                    right=Num(value="10")
                  ), 
                  right=Num(value="1")
                )
              ]
            )",
          },
          {
            R"(
              10 / 10;
            )",
            R"(
              Block=[
                Divide(
                  left=Num(value="10"), 
                  right=Num(value="10")
                )
              ]
            )",
          },

      };

      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context* main_context = obj_cast<Context*>(shrd_context.get());
      setUpContext(main_context); 

      for(size_t i = 0; i < get_arr_size(source_arr); i++) {
        AstGenerator ast_generator;
        NodeParser node_parser;

        ast_generator.attach_context(main_context);

        const std::string& source_code = source_arr[i][0];
        const std::string ast_output = strip_white_space(source_arr[i][1]);

        ast_generator.set_source(source_code.c_str());

        SmartASTNode ast_root = ast_generator.parse();

        const auto &errors = ast_generator.get_syntax_errors();
        
        for(size_t i = 0; i < errors.size(); i++) {
          const SyntaxError& syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        std::string result = node_parser.node_to_string(ast_root);

        Logger::info(result);


        result = strip_white_space(result);

        assertm("Must NOT Contain Errors", errors.size() == 0);

        assertm("AST Structure MUST MATCH", result == ast_output);

      }


      BASIC_AST_TEST(
        "(8 + 1) / 2",
        R"(
        Block=[
          Divide(
            left=Add(
              left=Num(value="8"), 
              right=Num(value="1")
            ), 
            right=Num(value="2")
          )
        ]
        )"
      );


      



    }

    TEST_BLOCK("Happy Function Definition") {
      BASIC_AST_TEST(
        R"(
          func func1() {
            print(1)
          }
        )",

        R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      FuncCall=(
        Callee=(Id(value="print"))
        Args=(
          Num(value="1")
        )
      )
    ]
  )
]
        )"
      );

      BASIC_AST_TEST(
        R"(
          func func1(a) {
            print(1)
          }
        )",

        R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(
      Id(value="a")
    ),
    Body=[
      FuncCall=(
        Callee=(Id(value="print"))
        Args=(
          Num(value="1")
        )
      )
    ]
  )
]
        )"
      );

      BASIC_AST_TEST(
        R"(
          func func1(a, b) {
            print(a, b)
          }
        )",

        R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(
      Id(value="a"),
      Id(value="b")
    ),
    Body=[
      FuncCall=(
        Callee=(Id(value="print"))
        Args=(
          Id(value="a"),
          Id(value="b")
        )
      )
    ]
  )
]
        )"
      );

    }

    TEST_BLOCK("Happy Return Statement") {
      BASIC_AST_TEST(
        R"(
          func func1(a, b) {
            print(a, b)
            return 1
          }
        )",

        R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(
      Id(value="a"),
      Id(value="b")
    ),
    Body=[
      FuncCall=(
        Callee=(Id(value="print"))
        Args=(
          Id(value="a"),
          Id(value="b")
        )
      ),
      Return(
        expr=Num(value="1")
      )
    ]
  )
]
        )"
      );

      BASIC_AST_TEST(
        R"(
          func func1(a, b) {
            print(a, b)
            return 1}
        )",

        R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(
      Id(value="a"),
      Id(value="b")
    ),
    Body=[
      FuncCall=(
        Callee=(Id(value="print"))
        Args=(
          Id(value="a"),
          Id(value="b")
        )
      ),
      Return(
        expr=Num(value="1")
      )
    ]
  )
]
        )"
      );

      // Nested Return OK
      BASIC_AST_TEST(
        R"(
          func func1(a, b) {
            if(1) {
              if(a == 1) {
                while(0) {
                  return 1
                }
              }
            }
          }
        )",

        R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(
      Id(value="a"),
      Id(value="b")
    ),
    Body=[
      ConditionalSequence=[
        IfBlock=(
          Condition=(Num(value="1"))
          Block=[
            ConditionalSequence=[
              IfBlock=(
                Condition=(RelationalEqualTo(
                  left=Id(value="a"), 
                  right=Num(value="1")
                ))
                Block=[
                  WhileBlock=(
                    Condition=(Num(value="0"))
                    Block=[
                      Return(
                        expr=Num(value="1")
                      )
                    ]
                  )
                ]
              )
            ]
          ]
        )
      ]
    ]
  )
]
        )"
      );

      BASIC_AST_TEST(
        R"(
          func func1(a, b) {
            print(a, b)
            if(a == 1) {
              return 1 + 1 == 2
            }
          }
        )",

        R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(
      Id(value="a"),
      Id(value="b")
    ),
    Body=[
      FuncCall=(
        Callee=(Id(value="print"))
        Args=(
          Id(value="a"),
          Id(value="b")
        )
      ),
      ConditionalSequence=[
        IfBlock=(
          Condition=(RelationalEqualTo(
            left=Id(value="a"), 
            right=Num(value="1")
          ))
          Block=[
            Return(
              expr=RelationalEqualTo(
                left=Add(
                  left=Num(value="1"), 
                  right=Num(value="1")
                ), 
                right=Num(value="2")
              )
            )
          ]
        )
      ]
    ]
  )
]
        )"
      );


    }


    TEST_BLOCK("Happy If Statement") {

      // NESTED IF STATEMENTS
      BASIC_AST_TEST(
        R"(
          if(22+1) {
            if(1) {
              if(3) {
              }
            }
          }
        )",

        R"(
Block=[
  ConditionalSequence=[
    IfBlock=(
      Condition=(Add(
        left=Num(value="22"), 
        right=Num(value="1")
      ))
      Block=[
        ConditionalSequence=[
          IfBlock=(
            Condition=(Num(value="1"))
            Block=[
              ConditionalSequence=[
                IfBlock=(
                  Condition=(Num(value="3"))
                  Block=[]
                )
              ]
            ]
          )
        ]
      ]
    )
  ]
]
        )"
      );

      BASIC_AST_TEST(
        R"(
          if(1) {
          }
        )",
        R"(
Block=[
  ConditionalSequence=[
    IfBlock=(
      Condition=(Num(value="1"))
      Block=[]
    )
  ]
]
        )"
      );

      BASIC_AST_TEST(
        R"(
          if(1+1) {
          }
        )",
        R"(
Block=[
  ConditionalSequence=[
    IfBlock=(
      Condition=(Add(
        left=Num(value="1"), 
        right=Num(value="1")
      ))
      Block=[]
    )
  ]
]
        )"
      );

      BASIC_AST_TEST(
        R"(
          if(1+1) {
          }
          1 + 2
          if(3) {
            print(1)
          }
        )",

        R"(
Block=[
  ConditionalSequence=[
    IfBlock=(
      Condition=(Add(
        left=Num(value="1"), 
        right=Num(value="1")
      ))
      Block=[]
    )
  ],
  Add(
    left=Num(value="1"), 
    right=Num(value="2")
  ),
  ConditionalSequence=[
    IfBlock=(
      Condition=(Num(value="3"))
      Block=[
        FuncCall=(
          Callee=(Id(value="print"))
          Args=(
            Num(value="1")
          )
        )
      ]
    )
  ]
]
        )"
      );

    }

    TEST_BLOCK("Happy While Loop") {


      // NESTED WHILE LOOP
      BASIC_AST_TEST(
        R"(
          while(22+1) {
            while(1) {
              while(3) {
              }
            }
          }
        )",

        R"(
Block=[
  WhileBlock=(
    Condition=(Add(
      left=Num(value="22"), 
      right=Num(value="1")
    ))
    Block=[
      WhileBlock=(
        Condition=(Num(value="1"))
        Block=[
          WhileBlock=(
            Condition=(Num(value="3"))
            Block=[]
          )
        ]
      )
    ]
  )
]
        )"
      );


      BASIC_AST_TEST(
        R"(
          while(22+1) {
            1+1
            2+2
          }

          (1 + 2 + 3) * 10

          while(1) {}
          while(1) {      }

          while(1) {
      
          }

        )",

        R"(

Block=[
  WhileBlock=(
    Condition=(Add(
      left=Num(value="22"), 
      right=Num(value="1")
    ))
    Block=[
      Add(
        left=Num(value="1"), 
        right=Num(value="1")
      ),
      Add(
        left=Num(value="2"), 
        right=Num(value="2")
      )
    ]
  ),
  Multiply(
    left=Add(
      left=Add(
        left=Num(value="1"), 
        right=Num(value="2")
      ), 
      right=Num(value="3")
    ), 
    right=Num(value="10")
  ),
  WhileBlock=(
    Condition=(Num(value="1"))
    Block=[]
  ),
  WhileBlock=(
    Condition=(Num(value="1"))
    Block=[]
  ),
  WhileBlock=(
    Condition=(Num(value="1"))
    Block=[]
  )
]
    )"

      );


      BASIC_AST_TEST(
        R"(
          while(1) {
            break
          }
        )",

        R"(
Block=[
  WhileBlock=(
    Condition=(Num(value="1"))
    Block=[
      Break()
    ]
  )
]
        )"
      );

      BASIC_AST_TEST(
        R"(
          while(1) {
            break
            1 + 2
          }
        )",

        R"(
Block=[
  WhileBlock=(
    Condition=(Num(value="1"))
    Block=[
      Break(),
      Add(
        left=Num(value="1"), 
        right=Num(value="2")
      )
    ]
  )
]
        )"
      );

      BASIC_AST_TEST(
        R"(
          while (1) {
            while(1) {
              break
            }
            break
          }
        )",

        R"(
Block=[
  WhileBlock=(
    Condition=(Num(value="1"))
    Block=[
      WhileBlock=(
        Condition=(Num(value="1"))
        Block=[
          Break()
        ]
      ),
      Break()
    ]
  )
]
        )"
      );

      // NOTE: IF statement backtracks the while loop in the outer scope
      BASIC_AST_TEST(
        R"(
          while (1) {
            while(1) {
              break
            }
            if(0) {
              break
            }
          }
        )",

        R"(
Block=[
  WhileBlock=(
    Condition=(Num(value="1"))
    Block=[
      WhileBlock=(
        Condition=(Num(value="1"))
        Block=[
          Break()
        ]
      ),
      ConditionalSequence=[
        IfBlock=(
          Condition=(Num(value="0"))
          Block=[
            Break()
          ]
        )
      ]
    ]
  )
]
        )"
      );

      BASIC_AST_TEST(
        R"(
          while(1) {
            if(0) {
              break
            }
            1 + 2
          }
        )",

        R"(
Block=[
  WhileBlock=(
    Condition=(Num(value="1"))
    Block=[
      ConditionalSequence=[
        IfBlock=(
          Condition=(Num(value="0"))
          Block=[
            Break()
          ]
        )
      ],
      Add(
        left=Num(value="1"), 
        right=Num(value="2")
      )
    ]
  )
]
      )");

    }

    TEST_BLOCK("Error Handling | Expression line breaks") {
      const std::string source_arr[][1] = {
        {
          R"(

            while(22+1) {
              1+1
              2+2

              (1 + 2 + 3) * 10

          )",
        },

        {

          R"(

            while(22+1 {
              1+1
              2+2

              (1 + 2 + 3) * 10

          )",
        },

        {

          // Expecting end of expression '\n', ';', '}' 
          R"(

            1 + 2 11

          )",
        },

        {

          R"(
            12;12 4

          )",

        },


        {
          R"(
            while(1) {
              1 1
            }
          )",
        },

        {

          // Unmatched '}'
          R"(

            }
            }
          )",
        },

        {

          R"(

            while(1) {


          )",
        },

        {

          R"(

            while() 

          )",
        },

        {

          R"(

            while() {}

          )",

        },

        {
          // Making sure there are no errors from valgrind while matching a keyword at the end of the stream
          R"(

            while)",

        },

      };

      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context* main_context = obj_cast<Context*>(shrd_context.get());
      setUpContext(main_context); 

      for(size_t i = 0; i < get_arr_size(source_arr); i++) {
        AstGenerator ast_generator;
        NodeParser node_parser;

        const std::string& source_code = source_arr[i][0];

        ast_generator.attach_context(main_context);
        ast_generator.set_source(source_code.c_str());

        SmartASTNode ast_root = ast_generator.parse();

        const auto &errors = ast_generator.get_syntax_errors();
        
        for(size_t i = 0; i < errors.size(); i++) {
          const SyntaxError& syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        assertm("Must Contain Errors", errors.size() > 0);

      }

    }

    TEST_BLOCK("SEMI COLON IGNORED")
    {
      const std::string source_arr[][1] = {
          {
            R"(
              ;while(22+1) {
              1+1
              2+2
            };

            (1 + 2 + 3) * 10; 11;;

            )",

          },

          {

            R"(
              ;;;;;
              1 + 2; 11;

            )",
          },

          {
            R"(
            a)" // End of Line
          },

          {

            R"(
              12;12;;;;

            )",
          },

          {

            R"(
              1   
              44
            )",
          },

          {

            R"(
              while(1+1) {
                1+1
              }
            )",
          },

          {
            R"(
              while (1+1) {
                1+1          }
            )",
          },

          {
            R"(
              while (1+1) {
                1+1;          }
            )",
          },

          {
            R"(
              while1 + 2;
            )",
          },

          {
            R"(
              while_ + 2;
            )",
          },

          {
            R"(
              whileeP + 2;
            )",
          },

      };

      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context* main_context = obj_cast<Context*>(shrd_context.get());
      setUpContext(main_context); 

      for(size_t i = 0; i < get_arr_size(source_arr); i++) {
        AstGenerator ast_generator;
        NodeParser node_parser;

        ast_generator.attach_context(main_context);

        const std::string& source_code = source_arr[i][0];

        ast_generator.set_source(source_code.c_str());

        SmartASTNode ast_root = ast_generator.parse();

        const auto &errors = ast_generator.get_syntax_errors();
        
        for(size_t i = 0; i < errors.size(); i++) {
          const SyntaxError& syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        std::string result = node_parser.node_to_string(ast_root);

        Logger::info(result);


        assertm("Must NOT Contain Errors", errors.size() == 0);

    }
      // Combining semi-colon and new line
      BASIC_AST_TEST(
        R"(
          decl a = 1;
          decl b = 2;

          sys.stdout(a, b)

          b;
        )",

        R"(
Block=[
  Decl(
    Name="a",
    Init=Num(value="1")
  ),
  Decl(
    Name="b",
    Init=Num(value="2")
  ),
  FuncCall=(
    Callee=(GetMember(
      obj_or_expr=Id(value="sys"), 
      member_id=Id(value="stdout")
    ))
    Args=(
      Id(value="a"),
      Id(value="b")
    )
  ),
  Id(value="b")
]
        )"
      );

    }

    TEST_BLOCK("RESERVED KEYWORD TESTS") {
      const std::string source_arr[][1] = {
        {

          R"(
            while + 1;
          )",

        },

        {

          R"(
            while (1) {
              continue 
              * 1;
            }
          )",

        },

        {

          R"(
            while (1) {
              break 
              * 1;
            }
          )",

        },

        {
          R"(
            while+2;
          )",
        },

        {
          R"(
            while{};
          )",
        },

      };

      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context* main_context = obj_cast<Context*>(shrd_context.get());
      setUpContext(main_context); 

      for(size_t i = 0; i < get_arr_size(source_arr); i++) {
        AstGenerator ast_generator;
        NodeParser node_parser;

        const std::string& source_code = source_arr[i][0];

        ast_generator.attach_context(main_context);
        ast_generator.set_source(source_code.c_str());

        SmartASTNode ast_root = ast_generator.parse();

        const auto &errors = ast_generator.get_syntax_errors();
        
        for(size_t i = 0; i < errors.size(); i++) {
          const SyntaxError& syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        std::string result = node_parser.node_to_string(ast_root);

        Logger::info(result);

        assertm("Must Contain Errors", errors.size() != 0);

    }

  }



  }


  TEST_SECTION("Advanced Tests") {

    TEST_BLOCK("Function Definition | Failing Tests")
    {
      const std::string source_arr[][1] = {
          {

          // Missing Function Name
          R"(
            func 
          )",

          },

          // NOT A FUNCTION CALL
          {
            R"(
              func()
            )",
          },

          // Missing Opening '{'
          {
            R"(
              func a() 

            )",
          },
          {
            R"(
              func a() 
              }

            )",
          },

          // Missing Closing '}'
          {
            R"(
              func a() {

            )",
          },

          // Missing Closing ')'
          {
            R"(
              func a(
            )",
          },

          // Missing Closing ')'
          {
            R"(
              func a(b,
            )",
          },


          // Parameters as expressions
          {
            R"(
              func a(b+1, c+1) {
              }
            )",
          },

          // Function Definition inside of a function forbidden
          // Function Definition only possible at the top level
          // TODO: Introduce lambdas for this reason
          {
            R"(
              func a(b, c) {
                func a1(d, e) {
                }
              }
            )",
          },

          {
            R"(
              while(1) {
                func a1(d, e) {
                  return d + e
                }
              }
            )",
          },
      };

      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context *main_context = obj_cast<Context *>(shrd_context.get());
      setUpContext(main_context);

      for (size_t i = 0; i < get_arr_size(source_arr); i++)
      {
        AstGenerator ast_generator;
        NodeParser node_parser;

        const std::string &source_code = source_arr[i][0];

        ast_generator.attach_context(main_context);
        ast_generator.set_source(source_code.c_str());

        SmartASTNode ast_root = ast_generator.parse();

        const auto &errors = ast_generator.get_syntax_errors();

        for (size_t i = 0; i < errors.size(); i++)
        {
          const SyntaxError &syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        std::string result = node_parser.node_to_string(ast_root);

        Logger::info(result);

        assertm("Must Contain Errors", errors.size() != 0);
      }
    }



    TEST_BLOCK("Failing Tests | Break/Continue Keyword Out Of The Control Flow Loop") {
      const std::string source_arr[][1] = {

        // START: BREAK KEYWORD
        {

          R"(
            1
            break
          )",

        },

        {
          R"(
            while(2) {
            }
            break
          )",
        },

        {
          R"(
            break;
          )",
        },

        {
          R"(
            if(0) {
              break;
            }
          )",
        },

        // NESTED
        {
          R"(
            if(0) {
              if(1) {
                break;
              }
            }
          )",
        },

        // INSIDE OF A FUNCTION
        {
          R"(
            func func1() {
              break
            }
          )",
        },
        // END: BREAK KEYWORD

        // START: CONTINUE KEYWORD
        {

          R"(
            1
            continue
          )",

        },

        {
          R"(
            while(2) {
            }
            continue
          )",
        },

        {
          R"(
            continue;
          )",
        },

        {
          R"(
            if(0) {
              continue;
            }
          )",
        },

        // NESTED
        {
          R"(
            if(0) {
              if(1) {
                continue;
              }
            }
          )",
        },

        // INSIDE OF A FUNCTION
        {
          R"(
            func func1() {
              continue;
            }
          )",
        },
        // END: CONTINUE KEYWORD

      };

      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context* main_context = obj_cast<Context*>(shrd_context.get());
      setUpContext(main_context); 

      for(size_t i = 0; i < get_arr_size(source_arr); i++) {
        AstGenerator ast_generator;
        NodeParser node_parser;

        const std::string& source_code = source_arr[i][0];

        ast_generator.attach_context(main_context);
        ast_generator.set_source(source_code.c_str());

        assertm("Block Stack Empty", ast_generator.block_stack.size() == 0);

        SmartASTNode ast_root = ast_generator.parse();

        assertm("Block Stack Clearned", ast_generator.block_stack.size() == 0);

        const auto &errors = ast_generator.get_syntax_errors();
        
        for(size_t i = 0; i < errors.size(); i++) {
          const SyntaxError& syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        std::string result = node_parser.node_to_string(ast_root);

        Logger::info(result);

        assertm("Must Contain Errors", errors.size() != 0);

      }

    }

    TEST_BLOCK("Failing Tests | Return Keyword Out Of The Function Reach/Scope") {
      const std::string source_arr[][1] = {
        {

          R"(
            return 1
          )",

        },

        {
          R"(
            while(2) {
            }
            return 2
          )",
        },

        {
          R"(
            if(0) {
              return 0;
            }
          )",
        },

        {
          R"(
            while(0) {
              return 0;
            }
          )",
        },

        {
          R"(
            if(0) {
              while(0) {
                return 0
              }
            }
          )",
        },

        // NESTED
        {
          R"(
            if(0) {
              if(1) {
                return 1;
              }
            }
          )",
        },

      };

      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context* main_context = obj_cast<Context*>(shrd_context.get());
      setUpContext(main_context); 

      for(size_t i = 0; i < get_arr_size(source_arr); i++) {
        AstGenerator ast_generator;
        NodeParser node_parser;

        const std::string& source_code = source_arr[i][0];

        ast_generator.attach_context(main_context);
        ast_generator.set_source(source_code.c_str());

        assertm("Block Stack Empty", ast_generator.block_stack.size() == 0);

        SmartASTNode ast_root = ast_generator.parse();

        assertm("Block Stack Clearned", ast_generator.block_stack.size() == 0);

        const auto &errors = ast_generator.get_syntax_errors();
        
        for(size_t i = 0; i < errors.size(); i++) {
          const SyntaxError& syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        std::string result = node_parser.node_to_string(ast_root);

        Logger::info(result);

        assertm("Must Contain Errors", errors.size() != 0);

      }

    }

    TEST_BLOCK("Arithmetic Operator Precedence") {
      const std::string source_arr[][2] = {
          {
              R"(
              1 + 3 * 10;
            )",
              R"(
              Block=[
                Add(
                  left=Num(value="1"), 
                  right=Multiply(
                    left=Num(value="3"), 
                    right=Num(value="10")
                  )
                )
              ]
            )",
          },

          {
              R"(
              1 * 3 + 10 * 2;
            )",
              R"(
Block=[
  Add(
    left=Multiply(
      left=Num(value="1"), 
      right=Num(value="3")
    ), 
    right=Multiply(
      left=Num(value="10"), 
      right=Num(value="2")
    )
  )
]
            )",
          },
          {
              R"(
    (1 + (2 * (3 + 4))) * 5;
  )",
              R"(
Block=[
  Multiply(
    left=Add(
      left=Num(value="1"),
      right=Multiply(
        left=Num(value="2"),
        right=Add(
          left=Num(value="3"),
          right=Num(value="4")
        )
      )
    ),
    right=Num(value="5")
  )
]
  )",
          },

// Long Precedence Chain
{
  R"(
    1 + 2 * 3 + 4 * 5 + 6;
  )",
  R"(
Block=[
  Add(
    left=Add(
      left=Add(
        left=Num(value="1"),
        right=Multiply(
          left=Num(value="2"),
          right=Num(value="3")
        )
      ),
      right=Multiply(
        left=Num(value="4"),
        right=Num(value="5")
      )
    ),
    right=Num(value="6")
  )
]
  )",
},
// Parentheses + Mixed Precedence
{
  R"(
    (1 + 2) * (3 + 4 * 5);
  )",
  R"(
Block=[
  Multiply(
    left=Add(
      left=Num(value="1"),
      right=Num(value="2")
    ),
    right=Add(
      left=Num(value="3"),
      right=Multiply(
        left=Num(value="4"),
        right=Num(value="5")
      )
    )
  )
]
  )",
},
{
  R"(
    1 + 2;
    3 * 4;
    5 + 6 * 7;
  )",
  R"(
Block=[
  Add(
    left=Num(value="1"),
    right=Num(value="2")
  ),
  Multiply(
    left=Num(value="3"),
    right=Num(value="4")
  ),
  Add(
    left=Num(value="5"),
    right=Multiply(
      left=Num(value="6"),
      right=Num(value="7")
    )
  )
]
  )",
},
      };


      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context* main_context = obj_cast<Context*>(shrd_context.get());
      setUpContext(main_context); 

      for(size_t i = 0; i < get_arr_size(source_arr); i++) {
        AstGenerator ast_generator;
        NodeParser node_parser;

        const std::string& source_code = source_arr[i][0];
        const std::string ast_output = strip_white_space(source_arr[i][1]);

        ast_generator.attach_context(main_context);
        ast_generator.set_source(source_code.c_str());

        SmartASTNode ast_root = ast_generator.parse();

        const auto &errors = ast_generator.get_syntax_errors();
        
        for(size_t i = 0; i < errors.size(); i++) {
          const SyntaxError& syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        std::string result = node_parser.node_to_string(ast_root);

        Logger::info(result);


        result = strip_white_space(result);

        assertm("Must NOT Contain Errors", errors.size() == 0);

        assertm("AST Structure MUST MATCH", result == ast_output);

      }

    }

  }

  TEST_BLOCK("Relational Operators | Basic Tests") {

    BASIC_AST_TEST(
      R"(
        1 < 2
      )",

      R"(
Block=[
  RelationalLessThan(
    left=Num(value="1"), 
    right=Num(value="2")
  )
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        1 > 2
      )",

      R"(
Block=[
  RelationalGreaterThan(
    left=Num(value="1"), 
    right=Num(value="2")
  )
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        1 >= 2
      )",

      R"(
Block=[
  RelationalGreaterThanEqualTo(
    left=Num(value="1"), 
    right=Num(value="2")
  )
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        1 <= 2
      )",

      R"(
Block=[
  RelationalLessThanEqualTo(
    left=Num(value="1"), 
    right=Num(value="2")
  )
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        1 == 2
      )",

      R"(
Block=[
  RelationalEqualTo(
    left=Num(value="1"), 
    right=Num(value="2")
  )
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        1 != 2
      )",

      R"(
Block=[
  RelationalNotEqualTo(
    left=Num(value="1"), 
    right=Num(value="2")
  )
]
      )"
    );


    BASIC_AST_TEST(
      R"(
        1 + 1 > 2 + 2
      )",

      R"(
Block=[
  RelationalGreaterThan(
    left=Add(
      left=Num(value="1"), 
      right=Num(value="1")
    ), 
    right=Add(
      left=Num(value="2"), 
      right=Num(value="2")
    )
  )
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        1 + 1 < 2 + 2
      )",

      R"(
Block=[
  RelationalLessThan(
    left=Add(
      left=Num(value="1"), 
      right=Num(value="1")
    ), 
    right=Add(
      left=Num(value="2"), 
      right=Num(value="2")
    )
  )
]
      )"
    );


  }

  TEST_BLOCK("Logical Operators | Basic Tests") {

    BASIC_AST_TEST(
      R"(
        1 && 2
      )",

      R"(
Block=[
  LogicalAnd(
    left=Num(value="1"), 
    right=Num(value="2")
  )
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        1 == 1 && 2
      )",

      R"(
Block=[
  LogicalAnd(
    left=RelationalEqualTo(
      left=Num(value="1"), 
      right=Num(value="1")
    ), 
    right=Num(value="2")
  )
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        1 + 1 && 2
      )",

      R"(
Block=[
  LogicalAnd(
    left=Add(
      left=Num(value="1"), 
      right=Num(value="1")
    ), 
    right=Num(value="2")
  )
]
      )"
    );


    BASIC_AST_TEST(
      R"(
        1 || 2
      )",

      R"(
Block=[
  LogicalOr(
    left=Num(value="1"), 
    right=Num(value="2")
  )
]
      )"
    );


    // NOTE: THE LOGICAL OR TAKES PRECEDENCE/PRIORITY OVER THE LOGICAL AND
    BASIC_AST_TEST(
      R"(
        1 && 4 || 2 && 3
      )",

      R"(
Block=[
  LogicalOr(
    left=LogicalAnd(
      left=Num(value="1"), 
      right=Num(value="4")
    ), 
    right=LogicalAnd(
      left=Num(value="2"), 
      right=Num(value="3")
    )
  )
]
      )"
    );


  }


  TEST_SECTION("Assignment Expressions") {

    TEST_BLOCK("Assignment Expressions | Basic Tests")
    {

      BASIC_AST_TEST(
          R"(
          d = 1
        )",

          R"(
        Block=[
          AssignmentExpression(
            left=Id(value="d"), 
            right=Num(value="1")
          )
        ]
        )");

      BASIC_AST_TEST(
          R"(
        ((d) = 1)
      )",

          R"(
Block=[
  AssignmentExpression(
    left=Id(value="d"), 
    right=Num(value="1")
  )
]
      )");

      BASIC_AST_TEST(
        R"(
        ((d)) = 1
        )",

          R"(
Block=[
  AssignmentExpression(
    left=Id(value="d"), 
    right=Num(value="1")
  )
]
      )");

      BASIC_AST_TEST(
          R"(
        d = 1
        d = 2
      )",

          R"(
Block=[
  AssignmentExpression(
    left=Id(value="d"), 
    right=Num(value="1")
  ),
  AssignmentExpression(
    left=Id(value="d"), 
    right=Num(value="2")
  )
]
      )");

      BASIC_AST_TEST(
          R"(
        while(a = 3) {
          d = 1
          d = 2
        }
      )",

          R"(
Block=[
  WhileBlock=(
    Condition=(AssignmentExpression(
      left=Id(value="a"), 
      right=Num(value="3")
    ))
    Block=[
      AssignmentExpression(
        left=Id(value="d"), 
        right=Num(value="1")
      ),
      AssignmentExpression(
        left=Id(value="d"), 
        right=Num(value="2")
      )
    ]
  )
]
      )");

      // Chaining Assignment Expressions OK | Right Associativity
      BASIC_AST_TEST(
          R"(
          a = b = 1
      )",

          R"(
Block=[
  AssignmentExpression(
    left=Id(value="a"), 
    right=AssignmentExpression(
      left=Id(value="b"), 
      right=Num(value="1")
    )
  )
]
      )");

    }

    TEST_BLOCK("Assignment Expressions | Failing Tests")
    {
      const std::string source_arr[][1] = {
          {

              R"(
            a =
          )",

          },

          // NOTE: ONLY LValue is assignable
          {
            R"(
              1 = 3;
            )",
          },
          {
            R"(
              1+1 = 3;
            )",
          },
          {
            R"(
              a+b = 3;
            )",
          },
          // TODO: storeSubsript is also assignable

          {
            R"(
              y = == 1
            )",
          },

          // CAN'T ASSIGN RESERVED KEYWORDS
          {
            R"(
              func = 1
            )"
          },

          {
            R"(
              null = 1
            )"
          },

          {
            R"(
              true = 1
            )"
          },

          {
            R"(
              false = 1
            )"
          },

      };

      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context *main_context = obj_cast<Context *>(shrd_context.get());
      setUpContext(main_context);

      for (size_t i = 0; i < get_arr_size(source_arr); i++)
      {
        AstGenerator ast_generator;
        NodeParser node_parser;

        const std::string &source_code = source_arr[i][0];

        ast_generator.attach_context(main_context);
        ast_generator.set_source(source_code.c_str());

        SmartASTNode ast_root = ast_generator.parse();

        const auto &errors = ast_generator.get_syntax_errors();

        for (size_t i = 0; i < errors.size(); i++)
        {
          const SyntaxError &syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        std::string result = node_parser.node_to_string(ast_root);

        Logger::info(result);

        assertm("Must Contain Errors", errors.size() != 0);
      }
    }

  }

  TEST_SECTION("Unary Operator") {

    TEST_BLOCK("Unary Operator | Basic Tests") {
      BASIC_AST_TEST(
          R"(
            !1
      )",

          R"(
Block=[
  LogicalNot(
    expr=Num(value="1")
  )
]
      )");

      BASIC_AST_TEST(
          R"(
            !!1
      )",

          R"(
Block=[
  LogicalNot(
    expr=LogicalNot(
      expr=Num(value="1")
    )
  )
]
      )");

      BASIC_AST_TEST(
          R"(
            !(!(1))
      )",

          R"(
Block=[
  LogicalNot(
    expr=LogicalNot(
      expr=Num(value="1")
    )
  )
]
      )");

      BASIC_AST_TEST(
          R"(
            !(1 && !3)
      )",

          R"(
Block=[
  LogicalNot(
    expr=LogicalAnd(
      left=Num(value="1"), 
      right=LogicalNot(
        expr=Num(value="3")
      )
    )
  )
]
      )");

      BASIC_AST_TEST(
          R"(
            -1
      )",

          R"(
Block=[
  UnaryMinus(
    expr=Num(value="1")
  )
]

      )");

      BASIC_AST_TEST(
          R"(
            +1
      )",

          R"(
Block=[
  UnaryPlus(
    expr=Num(value="1")
  )
]

      )");

      BASIC_AST_TEST(
          R"(
            --1
      )",

          R"(
Block=[
  UnaryMinus(
    expr=UnaryMinus(
      expr=Num(value="1")
    )
  )
]
      )");

      BASIC_AST_TEST(
          R"(
            !-1
      )",

          R"(
Block=[
  LogicalNot(
    expr=UnaryMinus(
      expr=Num(value="1")
    )
  )
]
      )");

      BASIC_AST_TEST(
          R"(
            1 - -1 - --1
      )",

          R"(
Block=[
  Subtract(
    left=Subtract(
      left=Num(value="1"), 
      right=UnaryMinus(
        expr=Num(value="1")
      )
    ), 
    right=UnaryMinus(
      expr=UnaryMinus(
        expr=Num(value="1")
      )
    )
  )
]
      )");

    }

  }

  TEST_SECTION("Postfix Expressions") {


    TEST_BLOCK("Postfix Expressions | Basic Tests | Member Access") {

      BASIC_AST_TEST(
          R"(
            a.b
      )",

          R"(
Block=[
  GetMember(
    obj_or_expr=Id(value="a"), 
    member_id=Id(value="b")
  )
]

      )");


      BASIC_AST_TEST(
          R"(
            a
            .
            b
      )",

          R"(
Block=[
  GetMember(
    obj_or_expr=Id(value="a"), 
    member_id=Id(value="b")
  )
]

      )");

      // EXPRESSION GET MEMBER OK
      BASIC_AST_TEST(
      R"(
        (a+b).b;
      )",
      R"(
Block=[
  GetMember(
    obj_or_expr=Add(
      left=Id(value="a"), 
      right=Id(value="b")
    ), 
    member_id=Id(value="b")
  )
]
      )"
    );

      // Treated as expression
      BASIC_AST_TEST(
          R"(
            a.b + b
      )",

          R"(
Block=[
  Add(
    left=GetMember(
      obj_or_expr=Id(value="a"), 
      member_id=Id(value="b")
    ), 
    right=Id(value="b")
  )
]
      )");



      BASIC_AST_TEST(
          R"(
            a.b.c
      )",

          R"(
Block=[
  GetMember(
    obj_or_expr=GetMember(
      obj_or_expr=Id(value="a"), 
      member_id=Id(value="b")
    ), 
    member_id=Id(value="c")
  )
]
      )");

      BASIC_AST_TEST(
          R"(
            a.b.c.d
      )",

          R"(
Block=[
  GetMember(
    obj_or_expr=GetMember(
      obj_or_expr=GetMember(
        obj_or_expr=Id(value="a"), 
        member_id=Id(value="b")
      ), 
      member_id=Id(value="c")
    ), 
    member_id=Id(value="d")
  )
]
      )");

      // Obj as Expression
      BASIC_AST_TEST(
          R"(
            (1+1).b.c.d
      )",

          R"(
Block=[
  GetMember(
    obj_or_expr=GetMember(
      obj_or_expr=GetMember(
        obj_or_expr=Add(
          left=Num(value="1"), 
          right=Num(value="1")
        ), 
        member_id=Id(value="b")
      ), 
      member_id=Id(value="c")
    ), 
    member_id=Id(value="d")
  )
]
      )");

      // Chaining Member Access and Function Calls
      BASIC_AST_TEST(
          R"(
            a.b().c()()
      )",

          R"(
Block=[
  FuncCall=(
    Callee=(FuncCall=(
      Callee=(GetMember(
        obj_or_expr=FuncCall=(
          Callee=(GetMember(
            obj_or_expr=Id(value="a"), 
            member_id=Id(value="b")
          ))
          Args=()
        ), 
        member_id=Id(value="c")
      ))
      Args=()
    ))
    Args=()
  )
]
      )");


      TEST_BLOCK("Member Access | Failing Tests")
      {
        const std::string source_arr[][1] = {

          {
            R"(
              a.1
            )",
          },

          {
            R"(
              a.
            )",
          },

          {
            R"(
              a.)",
          },

          {
            R"(
              a
              .
              1
            )",
          },

          {
            R"(

            a(.b)

            )",
          },

          // Member Access + Keyword
          {
            R"(
              a.while
            )",
          },

          {
            R"(
              a.func
            )",
          },



        };

        // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
        UniquePtr<Context> shrd_context = makeUniqueContext();
        Context *main_context = obj_cast<Context *>(shrd_context.get());
        setUpContext(main_context);

        for (size_t i = 0; i < get_arr_size(source_arr); i++)
        {
          AstGenerator ast_generator;
          NodeParser node_parser;

          const std::string &source_code = source_arr[i][0];

          ast_generator.attach_context(main_context);
          ast_generator.set_source(source_code.c_str());

          SmartASTNode ast_root = ast_generator.parse();

          const auto &errors = ast_generator.get_syntax_errors();

          for (size_t i = 0; i < errors.size(); i++)
          {
            const SyntaxError &syntax_error = errors[i];
            Logger::info(syntax_error.get_error());
          }

          std::string result = node_parser.node_to_string(ast_root);

          Logger::info(result);

          assertm("Must Contain Errors", errors.size() != 0);
        }

      }


    }



    TEST_BLOCK("Postfix Expressions | Basic Tests | Function Call") {

      BASIC_AST_TEST(
          R"(
            func_call()
      )",

          R"(
Block=[
  FuncCall=(
    Callee=(Id(value="func_call"))
    Args=()
  )
]
      )");

      // CALL WITH WHITESPACE IN-BETWEEN OK
      BASIC_AST_TEST(
          R"(
            func_call(    )
      )",

          R"(
Block=[
  FuncCall=(
    Callee=(Id(value="func_call"))
    Args=()
  )
]
      )");

      BASIC_AST_TEST(
          R"(
            func_call(
            
              )
      )",

          R"(
Block=[
  FuncCall=(
    Callee=(Id(value="func_call"))
    Args=()
  )
]
      )");


      // NOTE: Chaining Postfix Operators
      BASIC_AST_TEST(
          R"(
            func_call()()
      )",

          R"(
Block=[
  FuncCall=(
    Callee=(FuncCall=(
      Callee=(Id(value="func_call"))
      Args=()
    ))
    Args=()
  )
]
      )");

        BASIC_AST_TEST(
          R"(
            func_call(a)(b)
          )",

          R"(
Block=[
  FuncCall=(
    Callee=(FuncCall=(
      Callee=(Id(value="func_call"))
      Args=(
        Id(value="a")
      )
    ))
    Args=(
      Id(value="b")
    )
  )
]
      )");

      BASIC_AST_TEST(
          R"(
            func_call(a)(b)(c)
          )",

          R"(
Block=[
  FuncCall=(
    Callee=(FuncCall=(
      Callee=(FuncCall=(
        Callee=(Id(value="func_call"))
        Args=(
          Id(value="a")
        )
      ))
      Args=(
        Id(value="b")
      )
    ))
    Args=(
      Id(value="c")
    )
  )
]
      )");

      BASIC_AST_TEST(
          R"(
            (func_call())()
      )",

          R"(
Block=[
  FuncCall=(
    Callee=(FuncCall=(
      Callee=(Id(value="func_call"))
      Args=()
    ))
    Args=()
  )
]
      )");

      BASIC_AST_TEST(
          R"(
            func_call(1)
      )",

          R"(
Block=[
  FuncCall=(
    Callee=(Id(value="func_call"))
    Args=(
      Num(value="1")
    )
  )
]
      )");


      BASIC_AST_TEST(
          R"(
            func_call(1, 2)
      )",

          R"(
Block=[
  FuncCall=(
    Callee=(Id(value="func_call"))
    Args=(
      Num(value="1"),
      Num(value="2")
    )
  )
]
      )");

      BASIC_AST_TEST(
          R"(
            func_call(1, 2,)
      )",

          R"(
Block=[
  FuncCall=(
    Callee=(Id(value="func_call"))
    Args=(
      Num(value="1"),
      Num(value="2")
    )
  )
]
      )");

      // Nested function call arguments
      BASIC_AST_TEST(
          R"(
            func_call(func_call(1), func_call(2))
      )",

          R"(
Block=[
  FuncCall=(
    Callee=(Id(value="func_call"))
    Args=(
      FuncCall=(
        Callee=(Id(value="func_call"))
        Args=(
          Num(value="1")
        )
      ),
      FuncCall=(
        Callee=(Id(value="func_call"))
        Args=(
          Num(value="2")
        )
      )
    )
  )
]
      )");

      TEST_BLOCK("Function Call | Failing Tests")
      {
        const std::string source_arr[][1] = {

          // NOT A FUNCTION CALL: func is a keyword
          {
            R"(
              func()
            )",

          },

          {
            R"(
              func_call(b,
            )",

          },

          {

            R"(
              func_call(b, b
            )",

          },

          {
            R"(
              func_call(b, b,
            )",

          },

          {
            R"(
              func_call(
            )",
          },

          {
            R"(
              func_call()(
            )",
          },

          {
            R"(
              func_call(,)
            )",
          },

          {
            "func_call(",
          },

          {
            "func_call()(",
          },

          {
            "func1(a,,b)"
          },
          {
            "func1(a,,b"
          },
          {
            "func1(a,,"
          },
          {
            "func1(a,,)"
          },

          // Arguments must be separated by a comma
          {
            "func1(a b)"
          },
        };

        // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
        UniquePtr<Context> shrd_context = makeUniqueContext();
        Context *main_context = obj_cast<Context *>(shrd_context.get());
        setUpContext(main_context);

        for (size_t i = 0; i < get_arr_size(source_arr); i++)
        {
          AstGenerator ast_generator;
          NodeParser node_parser;

          const std::string &source_code = source_arr[i][0];

          ast_generator.attach_context(main_context);
          ast_generator.set_source(source_code.c_str());

          SmartASTNode ast_root = ast_generator.parse();

          const auto &errors = ast_generator.get_syntax_errors();

          for (size_t i = 0; i < errors.size(); i++)
          {
            const SyntaxError &syntax_error = errors[i];
            Logger::info(syntax_error.get_error());
          }

          std::string result = node_parser.node_to_string(ast_root);

          Logger::info(result);

          assertm("Must Contain Errors", errors.size() != 0);
        }

      }



    }

  }

  TEST_BLOCK("Postfix in combination with Unary Operators | Basic Tests") {

    BASIC_AST_TEST(
      R"(
        -func_call()
      )",

          R"(
Block=[
  UnaryMinus(
    expr=FuncCall=(
      Callee=(Id(value="func_call"))
      Args=()
    )
  )
]
      )");


  }


  TEST_BLOCK("Decl Keyword Basic Tests") {
    BASIC_AST_TEST(
      R"(
        decl d = 1
      )",

      R"(
Block=[
  Decl(
    Name="d",
    Init=Num(value="1")
  )
]
      )");

    BASIC_AST_TEST(
      R"(
        decl d = 1
        decl d1 = 2
      )",

      R"(
Block=[
  Decl(
    Name="d",
    Init=Num(value="1")
  ),
  Decl(
    Name="d1",
    Init=Num(value="2")
  )
]
      )");

    BASIC_AST_TEST(
      R"(
        decl d = 1
        decl d1 = 2
        + 1
      )",

      R"(
Block=[
  Decl(
    Name="d",
    Init=Num(value="1")
  ),
  Decl(
    Name="d1",
    Init=Add(
      left=Num(value="2"), 
      right=Num(value="1")
    )
  )
]
      )");

    BASIC_AST_TEST(
      R"(
        decl d = 1
        decl d1 = 2
        1 + 1
      )",

      R"(
Block=[
  Decl(
    Name="d",
    Init=Num(value="1")
  ),
  Decl(
    Name="d1",
    Init=Num(value="2")
  ),
  Add(
    left=Num(value="1"), 
    right=Num(value="1")
  )
]
      )");


    BASIC_AST_TEST(
      R"(
        decl d = 1 + 1;
      )",

      R"(
Block=[
  Decl(
    Name="d",
    Init=Add(
      left=Num(value="1"), 
      right=Num(value="1")
    )
  )
]
      )");

    BASIC_AST_TEST(
      R"(
        while (1) {
          decl d = 1 + 1}
      )",

      R"(
Block=[
  WhileBlock=(
    Condition=(Num(value="1"))
    Block=[
      Decl(
        Name="d",
        Init=Add(
          left=Num(value="1"), 
          right=Num(value="1")
        )
      )
    ]
  )
]
      )");

    TEST_BLOCK("Decl Keyword | Failing Tests")
    {
      const std::string source_arr[][1] = {
          {

            R"(
              decl d = 1 1
            )",

          },

          {

            R"(
              decl d = 1  decl d1 = 1
            )",

          },

          {

            R"(
              (decl d = 1)
            )",

          },

          {
            R"(
              decl 
            )",
          },

          {
            R"(
              decl d
            )",
          },

          {
            R"(
              decl d =
            )",
          },

          {
            R"(
              func decl d = 1
            )",
          },
      };

      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context *main_context = obj_cast<Context *>(shrd_context.get());
      setUpContext(main_context);

      for (size_t i = 0; i < get_arr_size(source_arr); i++)
      {
        AstGenerator ast_generator;
        NodeParser node_parser;

        const std::string &source_code = source_arr[i][0];

        ast_generator.attach_context(main_context);
        ast_generator.set_source(source_code.c_str());

        SmartASTNode ast_root = ast_generator.parse();

        const auto &errors = ast_generator.get_syntax_errors();

        for (size_t i = 0; i < errors.size(); i++)
        {
          const SyntaxError &syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        std::string result = node_parser.node_to_string(ast_root);

        Logger::info(result);

        assertm("Must Contain Errors", errors.size() != 0);
      }
    }
  }

  TEST_BLOCK("Happy True, False, Null Keywords") {

      BASIC_AST_TEST(
      R"(
        true && false && null
      )",

      R"(
Block=[
  LogicalAnd(
    left=LogicalAnd(
      left=True(), 
      right=False()
    ), 
    right=Null()
  )
]
      )");

      BASIC_AST_TEST(
      R"(
        while(true) {
          decl b = null
        }
      )",

      R"(
Block=[
  WhileBlock=(
    Condition=(True())
    Block=[
      Decl(
        Name="b",
        Init=Null()
      )
    ]
  )
]
      )");

  }


  TEST_BLOCK("Postfix Expressions | Basic Tests | Store Member Subscript") {

    BASIC_AST_TEST(
      R"(
        a.b = 1;
      )",
      R"(
Block=[
  StoreMember(
    obj_or_expr=Id(value="a"), 
    subscript_member_id=Id(value="b"), 
    expr_to_store=Num(value="1")
  )
]
      )"
    );

    // ISOLATED WITHIN THE PARENTHESIS EXPRESSION OK
    BASIC_AST_TEST(
      R"(
        (a.b) = 1;
      )",
      R"(
Block=[
  StoreMember(
    obj_or_expr=Id(value="a"), 
    subscript_member_id=Id(value="b"), 
    expr_to_store=Num(value="1")
  )
]
      )"
    );
    
    
    // NESTED MEMBER ACCESS OK
    BASIC_AST_TEST(
      R"(
        a.b.c = 1;
      )",
      R"(
Block=[
  StoreMember(
    obj_or_expr=GetMember(
      obj_or_expr=Id(value="a"), 
      member_id=Id(value="b")
    ), 
    subscript_member_id=Id(value="c"), 
    expr_to_store=Num(value="1")
  )
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        (a.b).c = 1;
      )",
      R"(
Block=[
  StoreMember(
    obj_or_expr=GetMember(
      obj_or_expr=Id(value="a"), 
      member_id=Id(value="b")
    ), 
    subscript_member_id=Id(value="c"), 
    expr_to_store=Num(value="1")
  )
]
      )"
    );

      // EXPRESSION STORE MEMBER OK
      BASIC_AST_TEST(
      R"(
        (a+b).b = 1;
      )",
      R"(
Block=[
  StoreMember(
    obj_or_expr=Add(
      left=Id(value="a"), 
      right=Id(value="b")
    ), 
    subscript_member_id=Id(value="b"), 
    expr_to_store=Num(value="1")
  )
]
      )"
    );

      // CHAINING ASSIGNMENT EXPRESSION
      BASIC_AST_TEST(
      R"(
        (a+b).b = c.b = 1;
      )",
      R"(
Block=[
  StoreMember(
    obj_or_expr=Add(
      left=Id(value="a"), 
      right=Id(value="b")
    ), 
    subscript_member_id=Id(value="b"), 
    expr_to_store=StoreMember(
      obj_or_expr=Id(value="c"), 
      subscript_member_id=Id(value="b"), 
      expr_to_store=Num(value="1")
    )
  )
]
      )"
    );


    TEST_BLOCK("Store Member Subscript | Failing Tests")
    {
      const std::string source_arr[][1] = {
          {

            R"(
              a(.b) = 1;
            )",
          },

            // CANNOT STORE SUBSCRIPT ON THE RVALUE
          {

            R"(
              a.b.func1() = 1;
            )",

          },

      };

      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context *main_context = obj_cast<Context *>(shrd_context.get());
      setUpContext(main_context);

      for (size_t i = 0; i < get_arr_size(source_arr); i++)
      {
        AstGenerator ast_generator;
        NodeParser node_parser;

        const std::string &source_code = source_arr[i][0];

        ast_generator.attach_context(main_context);
        ast_generator.set_source(source_code.c_str());

        SmartASTNode ast_root = ast_generator.parse();

        const auto &errors = ast_generator.get_syntax_errors();

        for (size_t i = 0; i < errors.size(); i++)
        {
          const SyntaxError &syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        std::string result = node_parser.node_to_string(ast_root);

        Logger::info(result);

        assertm("Must Contain Errors", errors.size() != 0);
      }
    }

  }

  TEST_BLOCK("TRY/CATCH BLOCKS OK") {

      // Empty blocks of try and catch
      BASIC_AST_TEST(
      R"(
        try {
        } catch(e) {
         }
      )",
      R"(
Block=[
  TryBlock=(
    Block=[],
    CatchBlock=(
      CatchParam=(Id(value="e")),
      Block=[]
    )
  )
]
      )"
    );

      BASIC_AST_TEST(
      R"(
        try {
          1 + 3
        } catch(e) {
          2 + 4
        }
      )",
      R"(
Block=[
  TryBlock=(
    Block=[
      Add(
        left=Num(value="1"), 
        right=Num(value="3")
      )
    ],
    CatchBlock=(
      CatchParam=(Id(value="e")),
      Block=[
        Add(
          left=Num(value="2"), 
          right=Num(value="4")
        )
      ]
    )
  )
]
      )"
    );

      // Nested Try/Catch #1
      BASIC_AST_TEST(
      R"(
        try {
          1 + 3
        } catch(e) {
          try {
          } catch(e1) {
           }
        }
      )",
      R"(
Block=[
  TryBlock=(
    Block=[
      Add(
        left=Num(value="1"), 
        right=Num(value="3")
      )
    ],
    CatchBlock=(
      CatchParam=(Id(value="e")),
      Block=[
        TryBlock=(
          Block=[],
          CatchBlock=(
            CatchParam=(Id(value="e1")),
            Block=[]
          )
        )
      ]
    )
  )
]
      )"
    );

    TEST_BLOCK("Try/Catch Statements | Failing Tests")
    {
      const std::string source_arr[][1] = {
          {

            // No Catch Block
            R"(
              try {
              }
            )",
          },

          // No Catch Parameter
          {

            R"(

              try {
              } 
              catch () {
              }

            )",

          },

          // Catch Parameter MUST BE A NODEID
          {
            R"(

              try {
              } 
              catch (e+1) {
              }

            )",

          },
      };

      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context *main_context = obj_cast<Context *>(shrd_context.get());
      setUpContext(main_context);

      for (size_t i = 0; i < get_arr_size(source_arr); i++)
      {
        AstGenerator ast_generator;
        NodeParser node_parser;

        const std::string &source_code = source_arr[i][0];

        ast_generator.attach_context(main_context);
        ast_generator.set_source(source_code.c_str());

        SmartASTNode ast_root = ast_generator.parse();

        const auto &errors = ast_generator.get_syntax_errors();

        for (size_t i = 0; i < errors.size(); i++)
        {
          const SyntaxError &syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        std::string result = node_parser.node_to_string(ast_root);

        Logger::info(result);

        assertm("Must Contain Errors", errors.size() != 0);
      }
    }


  }


  TEST_BLOCK("Throw Keyword OK")  {

      BASIC_AST_TEST(
      R"(
        throw 1;
      )",
      R"(
Block=[
  Throw(Num(value="1"))
]
      )"
    );

      BASIC_AST_TEST(
      R"(
        throw 1 + 1;
      )",
      R"(
Block=[
  Throw(Add(
    left=Num(value="1"), 
    right=Num(value="1")
  ))
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        func func1() {
          throw 1 + 1;
        }
      )",
      R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Throw(Add(
        left=Num(value="1"), 
        right=Num(value="1")
      ))
    ]
  )
]
      )"
    );

    // MEETS THE END OF LINE REQUIREMENT
    BASIC_AST_TEST(
      R"(
        func func1() {
          throw 1 + 1
          throw 3
        }
      )",
      R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Throw(Add(
        left=Num(value="1"), 
        right=Num(value="1")
      )),
      Throw(Num(value="3"))
    ]
  )
]
      )"
    );

    TEST_BLOCK("Throw Keyword | Failing Tests")
    {
      const std::string source_arr[][1] = {
          // END OF LINE EXPECTED
          {
            R"(
              throw 1 throw 1
            )",
          },

          // END OF LINE EXPECTED
          {

            R"(
              throw 1 1

            )",

          },

      };


      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context *main_context = obj_cast<Context *>(shrd_context.get());
      setUpContext(main_context);

      for (size_t i = 0; i < get_arr_size(source_arr); i++)
      {
        AstGenerator ast_generator;
        NodeParser node_parser;

        const std::string &source_code = source_arr[i][0];

        ast_generator.attach_context(main_context);
        ast_generator.set_source(source_code.c_str());

        SmartASTNode ast_root = ast_generator.parse();

        const auto &errors = ast_generator.get_syntax_errors();

        for (size_t i = 0; i < errors.size(); i++)
        {
          const SyntaxError &syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        std::string result = node_parser.node_to_string(ast_root);

        Logger::info(result);

        assertm("Must Contain Errors", errors.size() != 0);
      }
    }

  }

  TEST_BLOCK("Postfix Expressions | Basic Tests | Get Subscript") {

    BASIC_AST_TEST(
      R"(
        a[0]
      )",
      R"(
Block=[
  GetSubscript(
    obj_or_expr=Id(value="a"), 
    subscript_expr=Num(value="0")
  )
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        a[0][1]
      )",
      R"(
Block=[
  GetSubscript(
    obj_or_expr=GetSubscript(
      obj_or_expr=Id(value="a"), 
      subscript_expr=Num(value="0")
    ), 
    subscript_expr=Num(value="1")
  )
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        a[0+3][1+43]
      )",
      R"(
Block=[
  GetSubscript(
    obj_or_expr=GetSubscript(
      obj_or_expr=Id(value="a"), 
      subscript_expr=Add(
        left=Num(value="0"), 
        right=Num(value="3")
      )
    ), 
    subscript_expr=Add(
      left=Num(value="1"), 
      right=Num(value="43")
    )
  )
]
      )"
    );

    // TODO: Failing Tests

  }

  TEST_BLOCK("Postfix Expressions | Basic Tests | Store Subscript") {

    BASIC_AST_TEST(
      R"(
        a[0] = 1
      )",
      R"(
Block=[
  StoreSubscript(
    obj_or_expr=Id(value="a"), 
    subscript_expr=Num(value="0"), 
    expr_to_store=Num(value="1")
  )
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        a[0][1] = 3
      )",
      R"(
Block=[
  StoreSubscript(
    obj_or_expr=GetSubscript(
      obj_or_expr=Id(value="a"), 
      subscript_expr=Num(value="0")
    ), 
    subscript_expr=Num(value="1"), 
    expr_to_store=Num(value="3")
  )
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        a[0+3][1+43] = 4
      )",
      R"(
Block=[
  StoreSubscript(
    obj_or_expr=GetSubscript(
      obj_or_expr=Id(value="a"), 
      subscript_expr=Add(
        left=Num(value="0"), 
        right=Num(value="3")
      )
    ), 
    subscript_expr=Add(
      left=Num(value="1"), 
      right=Num(value="43")
    ), 
    expr_to_store=Num(value="4")
  )
]
      )"
    );

    // TODO: Failing Tests

  }



  TEST_BLOCK("Comments Ignored") {

    BASIC_AST_TEST(
      R"(

      // dddd

      1 // a
      + 2


      // aaaaaa

      2 + 2

      decl a = 1 // My Comment: End of Line Requirement OK

      a / d // Division OK

      
      a / // Division Conflict OK
      d 

      )",
      R"(
Block=[
  Add(
    left=Num(value="1"), 
    right=Num(value="2")
  ),
  Add(
    left=Num(value="2"), 
    right=Num(value="2")
  ),
  Decl(
    Name="a",
    Init=Num(value="1")
  ),
  Divide(
    left=Id(value="a"), 
    right=Id(value="d")
  ),
  Divide(
    left=Id(value="a"), 
    right=Id(value="d")
  )
]
      )"
    );


    BASIC_AST_TEST(
      R"(// Null Charater Comment)",
      R"(
        Block=[]
      )"
    );

    // Empty Comment
    BASIC_AST_TEST(
      R"(//)",
      R"(
        Block=[]
      )"
    );


    BASIC_AST_TEST(
      R"(1+1 // Comment)",
      R"(
Block=[
  Add(
    left=Num(value="1"), 
    right=Num(value="1")
  )
]
      )"
    );

    BASIC_AST_TEST(
      R"(decl a = 0 //Comment)",
      R"(
Block=[
  Decl(
    Name="a",
    Init=Num(value="0")
  )
]
      )"
    );


    BASIC_AST_TEST(
      R"(1+1//Comment)",
      R"(
Block=[
  Add(
    left=Num(value="1"), 
    right=Num(value="1")
  )
]
      )"
    );


  }


  TEST_BLOCK("Double-quote Strings") {

BASIC_AST_TEST_STR(
    R"(

      decl s = "aaa\\\""
    )",
R"(Block=[
  Decl(
    Name="s",
    Init=String(value="aaa\\\"")
  )
])"
    );

    // Can contain a new line. It is allowed in Decl - for now
    BASIC_AST_TEST_STR(
      R"(

      decl s = "aaa


      "
    )",
R"(Block=[
  Decl(
    Name="s",
    Init=String(value="aaa\n\n\n      ")
  )
])"
    );

// empty string
BASIC_AST_TEST_STR(R"(
  decl s = ""
)",
R"(Block=[
  Decl(
    Name="s",
    Init=String(value="")
  )
])");

// a backslash right before the closing quote must be an escaped backslash, not an escaped quote
BASIC_AST_TEST_STR(R"(
  decl s = "\\"
)", R"(Block=[
  Decl(
    Name="s",
    Init=String(value="\\")
  )
])");

// escaped quote in the middle; the string continues after it
BASIC_AST_TEST_STR(R"(
  decl s = "a\"b"
)", R"(Block=[
  Decl(
    Name="s",
    Init=String(value="a\"b")
  )
])");

// common escapes stay as written
BASIC_AST_TEST_STR(R"(
  decl s = "a\nb\t"
)", R"(Block=[
  Decl(
    Name="s",
    Init=String(value="a\nb\t")
  )
])");

// "\\" is one backslash; printed back as "\\"
BASIC_AST_TEST_STR(R"(
  decl s = "\\"
)", R"(Block=[
  Decl(
    Name="s",
    Init=String(value="\\")
  )
])");

// "a\"b" is a, quote, b; printed back as "a\"b"
BASIC_AST_TEST_STR(R"(
  decl s = "a\"b"
)", R"(Block=[
  Decl(
    Name="s",
    Init=String(value="a\"b")
  )
])");

// Other Expressions OK after string parsing
BASIC_AST_TEST_STR(R"(
  "a\"b"

  1 + 3

)", R"(Block=[
  String(value="a\"b"),
  Add(
    left=Num(value="1"), 
    right=Num(value="3")
  )
])");

BASIC_AST_TEST_STR(R"(
  "'a' bbbb"

)", R"(Block=[
  String(value="'a' bbbb")
])");

// "a\nb\t" is a real newline and tab; the printer shows them as \n and \t
BASIC_AST_TEST_STR(R"(
  decl s = "a\nb\t"
)", R"(Block=[
  Decl(
    Name="s",
    Init=String(value="a\nb\t")
  )
])");

// adjacent strings are two statements, not C-style concatenation
BASIC_AST_TEST_STR(R"(
  "a"
  "b"
)", R"(Block=[
  String(value="a"),
  String(value="b")
])");

// Comment inside of a string NOT a comment. It is part of the string
BASIC_AST_TEST_STR(R"(
  "a // MyString Comment"
)", R"(Block=[
  String(value="a // MyString Comment")
])");

// Subscript GET/access in a string OK
BASIC_AST_TEST_STR(R"(
  "abc"[0]
)", R"(Block=[
  GetSubscript(
    obj_or_expr=String(value="abc"), 
    subscript_expr=Num(value="0")
  )
])"
);

    TEST_BLOCK("Double quotes String Parsing | Failing Tests")
    {
      const std::string source_arr[][1] = {
          // No Mathing quotes
          {
            R"(
              "1111
            )",
          },

          // Null character OK
          {

            R"(")",

          },
          // ends right after a backslash
          { R"(decl s = "abc\)" },

          // the escaped quote consumes the closing quote
          { R"(decl s = "abc\")" },

          // a valid string, then an unterminated one
          { R"("ok" "bad)" },

          // unterminated string followed by more code
          { R"(
              decl s = "oops
              decl t = 1
          )" },
          // Every expression expected either a new line or a semi colon
          { R"( "a" "b" )" },

      };


      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context *main_context = obj_cast<Context *>(shrd_context.get());
      setUpContext(main_context);

      for (size_t i = 0; i < get_arr_size(source_arr); i++)
      {
        AstGenerator ast_generator;
        NodeParser node_parser;

        const std::string &source_code = source_arr[i][0];

        ast_generator.attach_context(main_context);
        ast_generator.set_source(source_code.c_str());

        SmartASTNode ast_root = ast_generator.parse();

        const auto &errors = ast_generator.get_syntax_errors();

        for (size_t i = 0; i < errors.size(); i++)
        {
          const SyntaxError &syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        std::string result = node_parser.node_to_string(ast_root);

        Logger::info(result);

        assertm("Must Contain Errors", errors.size() != 0);
      }
    }

  }


  TEST_BLOCK("Expression Comma") {

      BASIC_AST_TEST(
      R"(
        1, 3
      )",
      R"(
Block=[
  ExpressionComma=[
    Num(value="1"),
    Num(value="3")
  ]
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        a = (1, 2, 3, 4)
      )",
      R"(
Block=[
  AssignmentExpression(
    left=Id(value="a"), 
    right=ExpressionComma=[
      ExpressionComma=[
        ExpressionComma=[
          Num(value="1"),
          Num(value="2")
        ],
        Num(value="3")
      ],
      Num(value="4")
    ]
  )
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        1, 2, 3, 4
      )",
      R"(
Block=[
  ExpressionComma=[
    ExpressionComma=[
      ExpressionComma=[
        Num(value="1"),
        Num(value="2")
      ],
      Num(value="3")
    ],
    Num(value="4")
  ]
]
      )"
    );

    BASIC_AST_TEST(
      R"(
        1, 2, 3
      )",
      R"(
Block=[
  ExpressionComma=[
    ExpressionComma=[
      Num(value="1"),
      Num(value="2")
    ],
    Num(value="3")
  ]
]
      )"
    );

    // (Enclosed) Expression Comma in the declaration
    BASIC_AST_TEST(
      R"(
        decl c = (1, 2, 3)
      )",
      R"(
Block=[
  Decl(
    Name="c",
    Init=ExpressionComma=[
      ExpressionComma=[
        Num(value="1"),
        Num(value="2")
      ],
      Num(value="3")
    ]
  )
]
      )"
    );

  }


  TEST_BLOCK("Ternary Conditional Expression") {

    BASIC_AST_TEST(
      R"(
        1 ? 2 : 3
      )",
      R"(
Block=[
  TernaryExpression(
    condition=Num(value="1"),
    left=Num(value="2"), 
    right=Num(value="3")
  )
]
      )"
    );

    // NESTED OK
    BASIC_AST_TEST(
      R"(
        1 ? 2 : 3 ? 3 : 2
      )",
      R"(
Block=[
  TernaryExpression( 
    condition=Num(value="1"),
    left=Num(value="2"), 
    right=TernaryExpression( 
      condition=Num(value="3"),
      left=Num(value="3"), 
      right=Num(value="2")
    )
  )
]
      )"
    );

    TEST_BLOCK("Double quotes String Parsing | Failing Tests")
    {
      const std::string source_arr[][1] = {
          // SyntaxError: Invalid left-hand side in assignment
          {
            R"(
              (1 ? c : b) = 2
            )",
          },

      };


      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context *main_context = obj_cast<Context *>(shrd_context.get());
      setUpContext(main_context);

      for (size_t i = 0; i < get_arr_size(source_arr); i++)
      {
        AstGenerator ast_generator;
        NodeParser node_parser;

        const std::string &source_code = source_arr[i][0];

        ast_generator.attach_context(main_context);
        ast_generator.set_source(source_code.c_str());

        SmartASTNode ast_root = ast_generator.parse();

        const auto &errors = ast_generator.get_syntax_errors();

        for (size_t i = 0; i < errors.size(); i++)
        {
          const SyntaxError &syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        std::string result = node_parser.node_to_string(ast_root);

        Logger::info(result);

        assertm("Must Contain Errors", errors.size() != 0);
      }
    }


  }


  TEST_BLOCK("Lambda Expression Tests") {

    // Doesn't capture the global variable due to the global variable lookup determined at compile time.
    // This is a very clear optimization to eliminate the overhead of the name resolution wherever we can.
    BASIC_AST_TEST(
      R"(
        decl d = 0;

        lambda (d1, d2) {

          return lambda (a, b) {
              d
          }

        }

      )",
      R"(
Block=[
  Decl(
    Name="d",
    Init=Num(value="0")
  ),
  LambdaExpression=(
    Captured=(),
    Params=(
      Id(value="d1"),
      Id(value="d2")
    ),
    Body=[
      Return(
        expr=LambdaExpression=(
          Captured=(),
          Params=(
            Id(value="a"),
            Id(value="b")
          ),
          Body=[
            Id(value="d")
          ]
        )
      )
    ]
  )
]
      )"
    );


    // Variable Captured all the way up the nested lambda definition tree
    BASIC_AST_TEST(
      R"(

        func func1() {

          decl d = 0;

          lambda (d1, d2) {

            return lambda (a, b) {

              return lambda(a1, b2) {
                  return d
              }
            }

          }
        }

      )",
      R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="d",
        Init=Num(value="0")
      ),
      LambdaExpression=(
        Captured=(
          Id(value="d")
        ),
        Params=(
          Id(value="d1"),
          Id(value="d2")
        ),
        Body=[
          Return(
            expr=LambdaExpression=(
              Captured=(
                Id(value="d")
              ),
              Params=(
                Id(value="a"),
                Id(value="b")
              ),
              Body=[
                Return(
                  expr=LambdaExpression=(
                    Captured=(
                      Id(value="d")
                    ),
                    Params=(
                      Id(value="a1"),
                      Id(value="b2")
                    ),
                    Body=[
                      Return(
                        expr=Id(value="d")
                      )
                    ]
                  )
                )
              ]
            )
          )
        ]
      )
    ]
  )
]
      )"
    );

    // The "d" variable captured OK
    BASIC_AST_TEST(
      R"(
        func func1() {
          decl d = 0;

          lambda (d1, d2) {

            return lambda (a, b) {
              while (1) {
                return d
              }
            }

          }

        }

      )",
      R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="d",
        Init=Num(value="0")
      ),
      LambdaExpression=(
        Captured=(
          Id(value="d")
        ),
        Params=(
          Id(value="d1"),
          Id(value="d2")
        ),
        Body=[
          Return(
            expr=LambdaExpression=(
              Captured=(
                Id(value="d")
              ),
              Params=(
                Id(value="a"),
                Id(value="b")
              ),
              Body=[
                WhileBlock=(
                  Condition=(Num(value="1"))
                  Block=[
                    Return(
                      expr=Id(value="d")
                    )
                  ]
                )
              ]
            )
          )
        ]
      )
    ]
  )
]
      )"
    );
  
    // The "d" variable still captured OK when the local variable overshadows the global variable (with the same variable name)
    BASIC_AST_TEST(
      R"(

        decl d = 1

        func func1() {
          decl d = 0;

          lambda (d1, d2) {

            return lambda (a, b) {
              while (1) {
                return d
              }
            }

          }

        }

      )",
      R"(
Block=[
  Decl(
    Name="d",
    Init=Num(value="1")
  ),
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="d",
        Init=Num(value="0")
      ),
      LambdaExpression=(
        Captured=(
          Id(value="d")
        ),
        Params=(
          Id(value="d1"),
          Id(value="d2")
        ),
        Body=[
          Return(
            expr=LambdaExpression=(
              Captured=(
                Id(value="d")
              ),
              Params=(
                Id(value="a"),
                Id(value="b")
              ),
              Body=[
                WhileBlock=(
                  Condition=(Num(value="1"))
                  Block=[
                    Return(
                      expr=Id(value="d")
                    )
                  ]
                )
              ]
            )
          )
        ]
      )
    ]
  )
]
      )"
    ); 

    TEST_BLOCK("Lambda | Failing Tests")
    {
      const std::string source_arr[][1] = {
          // Break or continue inside of a lambda fails
          {
            R"(
            while(1) {
              lambda (a, b) {
                break;
              }

            }
            )",
          },

          {
            R"(
            while(1) {
              lambda (a, b) {
                continue;
              }
            }
            )",
          },

      };


      // IT IS OK FOR CONTEXT TO BE REUSED IN THIS CASE
      UniquePtr<Context> shrd_context = makeUniqueContext();
      Context *main_context = obj_cast<Context *>(shrd_context.get());
      setUpContext(main_context);

      for (size_t i = 0; i < get_arr_size(source_arr); i++)
      {
        AstGenerator ast_generator;
        NodeParser node_parser;

        const std::string &source_code = source_arr[i][0];

        ast_generator.attach_context(main_context);
        ast_generator.set_source(source_code.c_str());

        SmartASTNode ast_root = ast_generator.parse();

        const auto &errors = ast_generator.get_syntax_errors();

        for (size_t i = 0; i < errors.size(); i++)
        {
          const SyntaxError &syntax_error = errors[i];
          Logger::info(syntax_error.get_error());
        }

        std::string result = node_parser.node_to_string(ast_root);

        Logger::info(result);

        assertm("Must Contain Errors", errors.size() != 0);
      }
    }

    TEST_BLOCK("Advanced Tests") {
  // 1. Nothing to capture
  BASIC_AST_TEST(
    R"(
      lambda (a) { a }
    )",
    R"(
Block=[
  LambdaExpression=(
    Captured=(),
    Params=(
      Id(value="a")
    ),
    Body=[
      Id(value="a")
    ]
  )
]
    )"
  );

  // 2. Doesn't Capture a top level variable
  BASIC_AST_TEST(
    R"(
      decl a = 0;
      lambda (p) { a }
    )",
    R"(
Block=[
  Decl(
    Name="a",
    Init=Num(value="0")
  ),
  LambdaExpression=(
    Captured=(),
    Params=(
      Id(value="p")
    ),
    Body=[
      Id(value="a")
    ]
  )
]
    )"
  );

  // 3. A parameter shadows the outer variable: nothing captured
  BASIC_AST_TEST(
    R"(
      decl a = 0;
      lambda (a) { a }
    )",
    R"(
Block=[
  Decl(
    Name="a",
    Init=Num(value="0")
  ),
  LambdaExpression=(
    Captured=(),
    Params=(
      Id(value="a")
    ),
    Body=[
      Id(value="a")
    ]
  )
]
    )"
  );

  // 4. A local decl shadows the outer variable: nothing captured
  BASIC_AST_TEST(
    R"(
      decl d = 0;
      lambda (p) {
        decl d = 1;
        d
      }
    )",
    R"(
Block=[
  Decl(
    Name="d",
    Init=Num(value="0")
  ),
  LambdaExpression=(
    Captured=(),
    Params=(
      Id(value="p")
    ),
    Body=[
      Decl(
        Name="d",
        Init=Num(value="1")
      ),
      Id(value="d")
    ]
  )
]
    )"
  );

  // 5. Transitive capture through a middle lambda that has its own local "m"
  BASIC_AST_TEST(
    R"(
      decl d = 0; // Global Var - No Capture
      lambda (x) {
        decl m = 1;
        return lambda (y) {
          m;
          d
        }
      }
    )",
    R"(
Block=[
  Decl(
    Name="d",
    Init=Num(value="0")
  ),
  LambdaExpression=(
    Captured=(),
    Params=(
      Id(value="x")
    ),
    Body=[
      Decl(
        Name="m",
        Init=Num(value="1")
      ),
      Return(
        expr=LambdaExpression=(
          Captured=(
            Id(value="m")
          ),
          Params=(
            Id(value="y")
          ),
          Body=[
            Id(value="m"),
            Id(value="d")
          ]
        )
      )
    ]
  )
]
    )"
  );

  // 6. Captured order is first use, and duplicates are listed once
  BASIC_AST_TEST(
    R"(
      func func1() {
        decl a = 0;
        decl b = 0;
        lambda (p) {
          b;
          a;
          b
        }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="a",
        Init=Num(value="0")
      ),
      Decl(
        Name="b",
        Init=Num(value="0")
      ),
      LambdaExpression=(
        Captured=(
          Id(value="b"),
          Id(value="a")
        ),
        Params=(
          Id(value="p")
        ),
        Body=[
          Id(value="b"),
          Id(value="a"),
          Id(value="b")
        ]
      )
    ]
  )
]
    )"
  );

  // 7. Sibling lambdas: the parent captures the union
  BASIC_AST_TEST(
    R"(
      func func1() {
        decl a = 0;
        decl b = 0;
        lambda (p) {
          lambda (q) { a }
          lambda (r) { b }
        }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="a",
        Init=Num(value="0")
      ),
      Decl(
        Name="b",
        Init=Num(value="0")
      ),
      LambdaExpression=(
        Captured=(
          Id(value="a"),
          Id(value="b")
        ),
        Params=(
          Id(value="p")
        ),
        Body=[
          LambdaExpression=(
            Captured=(
              Id(value="a")
            ),
            Params=(
              Id(value="q")
            ),
            Body=[
              Id(value="a")
            ]
          ),
          LambdaExpression=(
            Captured=(
              Id(value="b")
            ),
            Params=(
              Id(value="r")
            ),
            Body=[
              Id(value="b")
            ]
          )
        ]
      )
    ]
  )
]
    )"
  );


  // Deeply Nested Sibling lambdas: the parent captures the parents/childrens all the way up the capture tree.
  // Child merges with the the parent and the parent becomes the child up the tree.
  BASIC_AST_TEST(
    R"(
      func func1() {
        decl a = 0;
        decl b = 0;
        decl c = 0;
        lambda() {
          lambda () {
            lambda () { a }
            lambda () { b }
            lambda () { c }
          }
        }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="a",
        Init=Num(value="0")
      ),
      Decl(
        Name="b",
        Init=Num(value="0")
      ),
      Decl(
        Name="c",
        Init=Num(value="0")
      ),
      LambdaExpression=(
        Captured=(
          Id(value="a"),
          Id(value="b"),
          Id(value="c")
        ),
        Params=(),
        Body=[
          LambdaExpression=(
            Captured=(
              Id(value="a"),
              Id(value="b"),
              Id(value="c")
            ),
            Params=(),
            Body=[
              LambdaExpression=(
                Captured=(
                  Id(value="a")
                ),
                Params=(),
                Body=[
                  Id(value="a")
                ]
              ),
              LambdaExpression=(
                Captured=(
                  Id(value="b")
                ),
                Params=(),
                Body=[
                  Id(value="b")
                ]
              ),
              LambdaExpression=(
                Captured=(
                  Id(value="c")
                ),
                Params=(),
                Body=[
                  Id(value="c")
                ]
              )
            ]
          )
        ]
      )
    ]
  )
]
    )"
  );

  BASIC_AST_TEST(
    R"(
      func func1() {
        decl a = 0;
        decl b = 0;
        decl c = 0;
        decl d = 0;
        lambda() {
          lambda () {
            lambda () { a }
            lambda () { b }
            lambda () { c }
            lambda () {
              lambda() { d }
            }
          }
        }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="a",
        Init=Num(value="0")
      ),
      Decl(
        Name="b",
        Init=Num(value="0")
      ),
      Decl(
        Name="c",
        Init=Num(value="0")
      ),
      Decl(
        Name="d",
        Init=Num(value="0")
      ),
      LambdaExpression=(
        Captured=(
          Id(value="a"),
          Id(value="b"),
          Id(value="c"),
          Id(value="d")
        ),
        Params=(),
        Body=[
          LambdaExpression=(
            Captured=(
              Id(value="a"),
              Id(value="b"),
              Id(value="c"),
              Id(value="d")
            ),
            Params=(),
            Body=[
              LambdaExpression=(
                Captured=(
                  Id(value="a")
                ),
                Params=(),
                Body=[
                  Id(value="a")
                ]
              ),
              LambdaExpression=(
                Captured=(
                  Id(value="b")
                ),
                Params=(),
                Body=[
                  Id(value="b")
                ]
              ),
              LambdaExpression=(
                Captured=(
                  Id(value="c")
                ),
                Params=(),
                Body=[
                  Id(value="c")
                ]
              ),
              LambdaExpression=(
                Captured=(
                  Id(value="d")
                ),
                Params=(),
                Body=[
                  LambdaExpression=(
                    Captured=(
                      Id(value="d")
                    ),
                    Params=(),
                    Body=[
                      Id(value="d")
                    ]
                  )
                ]
              )
            ]
          )
        ]
      )
    ]
  )
]
    )"
  );

  // 8. The outer lambda's own parameter is captured by the inner lambda,
  //    so the outer one captures nothing
  BASIC_AST_TEST(
    R"(
      decl a = 0;
      lambda (a) {
        return lambda (q) { a }
      }
    )",
    R"(
Block=[
  Decl(
    Name="a",
    Init=Num(value="0")
  ),
  LambdaExpression=(
    Captured=(),
    Params=(
      Id(value="a")
    ),
    Body=[
      Return(
        expr=LambdaExpression=(
          Captured=(
            Id(value="a")
          ),
          Params=(
            Id(value="q")
          ),
          Body=[
            Id(value="a")
          ]
        )
      )
    ]
  )
]
    )"
  );

  // 9. A decl inside a while block is not visible after the loop,
  //    so the later "x" is the captured outer one
  BASIC_AST_TEST(
    R"(
      func func1() {
        decl x = 0;
        lambda (p) {
          while (1) {
            decl x = 1
          }
          x
        }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="x",
        Init=Num(value="0")
      ),
      LambdaExpression=(
        Captured=(
          Id(value="x")
        ),
        Params=(
          Id(value="p")
        ),
        Body=[
          WhileBlock=(
            Condition=(Num(value="1"))
            Block=[
              Decl(
                Name="x",
                Init=Num(value="1")
              )
            ]
          ),
          Id(value="x")
        ]
      )
    ]
  )
]
    )"
  );

  // 10. Several constructs, each using a different outer variable
  BASIC_AST_TEST(
    R"(
      func func1() {
        decl a = 0;
        decl b = 0;
        decl c = 0;
        decl d = 0;
        lambda (p) {
          a;
          while (b) {
            c;
            return d
          }
        }
      }
    )",
    R"(

    Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="a",
        Init=Num(value="0")
      ),
      Decl(
        Name="b",
        Init=Num(value="0")
      ),
      Decl(
        Name="c",
        Init=Num(value="0")
      ),
      Decl(
        Name="d",
        Init=Num(value="0")
      ),
      LambdaExpression=(
        Captured=(
          Id(value="a"),
          Id(value="b"),
          Id(value="c"),
          Id(value="d")
        ),
        Params=(
          Id(value="p")
        ),
        Body=[
          Id(value="a"),
          WhileBlock=(
            Condition=(Id(value="b"))
            Block=[
              Id(value="c"),
              Return(
                expr=Id(value="d")
              )
            ]
          )
        ]
      )
    ]
  )
]
    )"
  );



  // 12. (Member): a member name is not a variable. Only "o" is captured
  BASIC_AST_TEST(
    R"(
      func func1() {
        decl x = 0;
        decl o = 0;
        lambda (p) { o.x }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="x",
        Init=Num(value="0")
      ),
      Decl(
        Name="o",
        Init=Num(value="0")
      ),
      LambdaExpression=(
        Captured=(
          Id(value="o")
        ),
        Params=(
          Id(value="p")
        ),
        Body=[
          GetMember(
            obj_or_expr=Id(value="o"), 
            member_id=Id(value="x")
          )
        ]
      )
    ]
  )
]
    )"
  );

  // 13. (Assign, Member, Subscript): stores capture the object and the index
  BASIC_AST_TEST(
    R"(
      func func1() {
        decl o = 0;
        decl i = 0;
        lambda (p) {
          o.x = 1;
          o[i] = 2
        }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="o",
        Init=Num(value="0")
      ),
      Decl(
        Name="i",
        Init=Num(value="0")
      ),
      LambdaExpression=(
        Captured=(
          Id(value="o"),
          Id(value="i")
        ),
        Params=(
          Id(value="p")
        ),
        Body=[
          StoreMember(
            obj_or_expr=Id(value="o"), 
            subscript_member_id=Id(value="x"), 
            expr_to_store=Num(value="1")
          ),
          StoreSubscript(
            obj_or_expr=Id(value="o"), 
            subscript_expr=Id(value="i"), 
            expr_to_store=Num(value="2")
          )
        ]
      )
    ]
  )
]
    )"
  );

  // 14. (TryCatch, Throw): the catch parameter is local to the catch block,
  //     so the "e" after the try is the captured outer one
  BASIC_AST_TEST(
    R"(
      decl e = 0;
      lambda (p) {
        try {
          throw 1
        } catch (e) {
          e
        }
        e
      }
    )",
    R"(
Block=[
  Decl(
    Name="e",
    Init=Num(value="0")
  ),
  LambdaExpression=(
    Captured=(),
    Params=(
      Id(value="p")
    ),
    Body=[
      TryBlock=(
        Block=[
          Throw(Num(value="1"))
        ],
        CatchBlock=(
          CatchParam=(Id(value="e")),
          Block=[
            Id(value="e")
          ]
        )
      ),
      Id(value="e")
    ]
  )
]
    )"
  );

  // 15. (Call): builtins are not captured
  BASIC_AST_TEST(
    R"(
      lambda (p) { array(p) }
    )",
    R"(
Block=[
  LambdaExpression=(
    Captured=(),
    Params=(
      Id(value="p")
    ),
    Body=[
      FuncCall=(
        Callee=(Id(value="array"))
        Args=(
          Id(value="p")
        )
      )
    ]
  )
]
    )"
  );

  // 16. (Func): a lambda inside a func captures the func's parameter
  BASIC_AST_TEST(
    R"(
      func f(x) {
        return lambda (y) { x }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="f",
    Params=(
      Id(value="x")
    ),
    Body=[
      Return(
        expr=LambdaExpression=(
          Captured=(
            Id(value="x")
          ),
          Params=(
            Id(value="y")
          ),
          Body=[
            Id(value="x")
          ]
        )
      )
    ]
  )
]
    )"
  );

  // 17. (Func): a lambda inside a func captures a local variable
  BASIC_AST_TEST(
    R"(
      func f() {
        decl g = 0;
        return lambda (y) { g }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="f",
    Params=(),
    Body=[
      Decl(
        Name="g",
        Init=Num(value="0")
      ),
      Return(
        expr=LambdaExpression=(
          Captured=(
            Id(value="g")
          ),
          Params=(
            Id(value="y")
          ),
          Body=[
            Id(value="g")
          ]
        )
      )
    ]
  )
]
    )"
  );

  // 18. Do not capture b if already scoped
  BASIC_AST_TEST(
    R"(
        lambda (a, b) {
          lambda(b, d) {
            b + d
          }
          return a + b
        }
    )",
    R"(
Block=[
  LambdaExpression=(
    Captured=(),
    Params=(
      Id(value="a"),
      Id(value="b")
    ),
    Body=[
      LambdaExpression=(
        Captured=(),
        Params=(
          Id(value="b"),
          Id(value="d")
        ),
        Body=[
          Add(
            left=Id(value="b"), 
            right=Id(value="d")
          )
        ]
      ),
      Return(
        expr=Add(
          left=Id(value="a"), 
          right=Id(value="b")
        )
      )
    ]
  )
]
    )"
  );

  // Catch Block Edge Case - Making sure that the catch parameter is not captured.
  BASIC_AST_TEST(
    R"(

      decl safe = lambda(f) {
        try {
          return f()
        } catch (e) {
          return e
        }
      }

    )",
    R"(
Block=[
  Decl(
    Name="safe",
    Init=LambdaExpression=(
      Captured=(),
      Params=(
        Id(value="f")
      ),
      Body=[
        TryBlock=(
          Block=[
            Return(
              expr=FuncCall=(
                Callee=(Id(value="f"))
                Args=()
              )
            )
          ],
          CatchBlock=(
            CatchParam=(Id(value="e")),
            Block=[
              Return(
                expr=Id(value="e")
              )
            ]
          )
        )
      ]
    )
  )
]
    )"
  );

  // Catch block Edge Case - the Catch Parameter must still be captured
    BASIC_AST_TEST(
    R"(

      decl safe = lambda(f) {
        try {
          return f()
        } catch (e) {
          lambda() {
            e
          }
        }
      }

    )",
    R"(
Block=[
  Decl(
    Name="safe",
    Init=LambdaExpression=(
      Captured=(),
      Params=(
        Id(value="f")
      ),
      Body=[
        TryBlock=(
          Block=[
            Return(
              expr=FuncCall=(
                Callee=(Id(value="f"))
                Args=()
              )
            )
          ],
          CatchBlock=(
            CatchParam=(Id(value="e")),
            Block=[
              LambdaExpression=(
                Captured=(
                  Id(value="e")
                ),
                Params=(),
                Body=[
                  Id(value="e")
                ]
              )
            ]
          )
        )
      ]
    )
  )
]
    )"
  );

TEST_BLOCK("Lambda Expression Tests | Block Scopes") {

  // 1. catch parameter is not a capture of the enclosing lambda (the bug that was found)
  BASIC_AST_TEST(
    R"(
      decl safe = lambda(f) {
        try {
          return f()
        } catch (e) {
          lambda() {
            e
          }
        }
      }
    )",
    R"(
Block=[
  Decl(
    Name="safe",
    Init=LambdaExpression=(
      Captured=(),
      Params=(
        Id(value="f")
      ),
      Body=[
        TryBlock=(
          Block=[
            Return(
              expr=FuncCall=(
                Callee=(Id(value="f"))
                Args=()
              )
            )
          ],
          CatchBlock=(
            CatchParam=(Id(value="e")),
            Block=[
              LambdaExpression=(
                Captured=(
                  Id(value="e")
                ),
                Params=(),
                Body=[
                  Id(value="e")
                ]
              )
            ]
          )
        )
      ]
    )
  )
]
    )"
  );

  // 2. decl inside an if block, used by a lambda in the same block
  BASIC_AST_TEST(
    R"(
      decl a = lambda(p) {
        if (1) {
          decl x = 1
          lambda() { x }
        }
      }
    )",
    R"(
Block=[
  Decl(
    Name="a",
    Init=LambdaExpression=(
      Captured=(),
      Params=(
        Id(value="p")
      ),
      Body=[
        ConditionalSequence=[
          IfBlock=(
            Condition=(Num(value="1"))
            Block=[
              Decl(
                Name="x",
                Init=Num(value="1")
              ),
              LambdaExpression=(
                Captured=(
                  Id(value="x")
                ),
                Params=(),
                Body=[
                  Id(value="x")
                ]
              )
            ]
          )
        ]
      ]
    )
  )
]
    )"
  );

  // 3. decl inside a while block, used by a lambda in the same block
  BASIC_AST_TEST(
    R"(
      decl a = lambda(p) {
        while (1) {
          decl x = 1
          lambda() { x }
        }
      }
    )",
    R"(
Block=[
  Decl(
    Name="a",
    Init=LambdaExpression=(
      Captured=(),
      Params=(
        Id(value="p")
      ),
      Body=[
        WhileBlock=(
          Condition=(Num(value="1"))
          Block=[
            Decl(
              Name="x",
              Init=Num(value="1")
            ),
            LambdaExpression=(
              Captured=(
                Id(value="x")
              ),
              Params=(),
              Body=[
                Id(value="x")
              ]
            )
          ]
        )
      ]
    )
  )
]
    )"
  );

  // 4. decl inside a try block, used by a lambda in the same block
  BASIC_AST_TEST(
    R"(
      decl a = lambda(p) {
        try {
          decl x = 1
          lambda() { x }
        } catch (e) {
          1
        }
      }
    )",
    R"(
Block=[
  Decl(
    Name="a",
    Init=LambdaExpression=(
      Captured=(),
      Params=(
        Id(value="p")
      ),
      Body=[
        TryBlock=(
          Block=[
            Decl(
              Name="x",
              Init=Num(value="1")
            ),
            LambdaExpression=(
              Captured=(
                Id(value="x")
              ),
              Params=(),
              Body=[
                Id(value="x")
              ]
            )
          ],
          CatchBlock=(
            CatchParam=(Id(value="e")),
            Block=[
              Num(value="1")
            ]
          )
        )
      ]
    )
  )
]
    )"
  );

  // 5. decl inside a catch block, used by a lambda in the same block (with the catch parameter too)
  BASIC_AST_TEST(
    R"(
      decl a = lambda(p) {
        try {
          1
        } catch (e) {
          decl y = 1
          lambda() { y }
          lambda() { e }
        }
      }
    )",
    R"(
Block=[
  Decl(
    Name="a",
    Init=LambdaExpression=(
      Captured=(),
      Params=(
        Id(value="p")
      ),
      Body=[
        TryBlock=(
          Block=[
            Num(value="1")
          ],
          CatchBlock=(
            CatchParam=(Id(value="e")),
            Block=[
              Decl(
                Name="y",
                Init=Num(value="1")
              ),
              LambdaExpression=(
                Captured=(
                  Id(value="y")
                ),
                Params=(),
                Body=[
                  Id(value="y")
                ]
              ),
              LambdaExpression=(
                Captured=(
                  Id(value="e")
                ),
                Params=(),
                Body=[
                  Id(value="e")
                ]
              )
            ]
          )
        )
      ]
    )
  )
]
    )"
  );

  // 6. catch parameter used from an if nested in the catch
  BASIC_AST_TEST(
    R"(
      decl a = lambda(p) {
        try {
          1
        } catch (e) {
          if (1) {
            lambda() { e }
          }
        }
      }
    )",
    R"(
Block=[
  Decl(
    Name="a",
    Init=LambdaExpression=(
      Captured=(),
      Params=(
        Id(value="p")
      ),
      Body=[
        TryBlock=(
          Block=[
            Num(value="1")
          ],
          CatchBlock=(
            CatchParam=(Id(value="e")),
            Block=[
              ConditionalSequence=[
                IfBlock=(
                  Condition=(Num(value="1"))
                  Block=[
                    LambdaExpression=(
                      Captured=(
                        Id(value="e")
                      ),
                      Params=(),
                      Body=[
                        Id(value="e")
                      ]
                    )
                  ]
                )
              ]
            ]
          )
        )
      ]
    )
  )
]
    )"
  );

  // 7. decl in an if nested in a while nested in a try nested in a catch
  BASIC_AST_TEST(
    R"(
      decl a = lambda(p) {
        while (1) {
          decl w = 1
          try {
            decl t = 1
            if (1) {
              decl i = 1
              lambda() { i; t; w }
            }
          } catch (e) {
            decl c = 1
            if (1) {
              lambda() { c; e; w }
            }
          }
        }
      }
    )",
    R"(
Block=[
  Decl(
    Name="a",
    Init=LambdaExpression=(
      Captured=(),
      Params=(
        Id(value="p")
      ),
      Body=[
        WhileBlock=(
          Condition=(Num(value="1"))
          Block=[
            Decl(
              Name="w",
              Init=Num(value="1")
            ),
            TryBlock=(
              Block=[
                Decl(
                  Name="t",
                  Init=Num(value="1")
                ),
                ConditionalSequence=[
                  IfBlock=(
                    Condition=(Num(value="1"))
                    Block=[
                      Decl(
                        Name="i",
                        Init=Num(value="1")
                      ),
                      LambdaExpression=(
                        Captured=(
                          Id(value="i"),
                          Id(value="t"),
                          Id(value="w")
                        ),
                        Params=(),
                        Body=[
                          Id(value="i"),
                          Id(value="t"),
                          Id(value="w")
                        ]
                      )
                    ]
                  )
                ]
              ],
              CatchBlock=(
                CatchParam=(Id(value="e")),
                Block=[
                  Decl(
                    Name="c",
                    Init=Num(value="1")
                  ),
                  ConditionalSequence=[
                    IfBlock=(
                      Condition=(Num(value="1"))
                      Block=[
                        LambdaExpression=(
                          Captured=(
                            Id(value="c"),
                            Id(value="e"),
                            Id(value="w")
                          ),
                          Params=(),
                          Body=[
                            Id(value="c"),
                            Id(value="e"),
                            Id(value="w")
                          ]
                        )
                      ]
                    )
                  ]
                ]
              )
            )
          ]
        )
      ]
    )
  )
]
    )"
  );

  // 8. a decl in a sibling block does not leak: the later lambda captures the outer x
  BASIC_AST_TEST(
    R"(
      func fun1() {
        decl x = 0
        decl a = lambda(p) {
          if (1) {
            decl x = 1
            1
          }
          lambda() { x }
        }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="fun1",
    Params=(),
    Body=[
      Decl(
        Name="x",
        Init=Num(value="0")
      ),
      Decl(
        Name="a",
        Init=LambdaExpression=(
          Captured=(
            Id(value="x")
          ),
          Params=(
            Id(value="p")
          ),
          Body=[
            ConditionalSequence=[
              IfBlock=(
                Condition=(Num(value="1"))
                Block=[
                  Decl(
                    Name="x",
                    Init=Num(value="1")
                  ),
                  Num(value="1")
                ]
              )
            ],
            LambdaExpression=(
              Captured=(
                Id(value="x")
              ),
              Params=(),
              Body=[
                Id(value="x")
              ]
            )
          ]
        )
      )
    ]
  )
]
    )"
  );

  // 9. a decl in a try block is not visible in the catch block
  BASIC_AST_TEST(
    R"(
      func func1() {
        decl x = 0
        decl a = lambda(p) {
          try {
            decl x = 1
            1
          } catch (e) {
            lambda() { x }
          }
        }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="x",
        Init=Num(value="0")
      ),
      Decl(
        Name="a",
        Init=LambdaExpression=(
          Captured=(
            Id(value="x")
          ),
          Params=(
            Id(value="p")
          ),
          Body=[
            TryBlock=(
              Block=[
                Decl(
                  Name="x",
                  Init=Num(value="1")
                ),
                Num(value="1")
              ],
              CatchBlock=(
                CatchParam=(Id(value="e")),
                Block=[
                  LambdaExpression=(
                    Captured=(
                      Id(value="x")
                    ),
                    Params=(),
                    Body=[
                      Id(value="x")
                    ]
                  )
                ]
              )
            )
          ]
        )
      )
    ]
  )
]
    )"
  );

  // 10. the catch parameter is not visible in the try block
  BASIC_AST_TEST(
    R"(
      func func1() {
        decl e = 0
        decl a = lambda(p) {
          try {
            lambda() { e }
          } catch (e) {
            1
          }
        }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="e",
        Init=Num(value="0")
      ),
      Decl(
        Name="a",
        Init=LambdaExpression=(
          Captured=(
            Id(value="e")
          ),
          Params=(
            Id(value="p")
          ),
          Body=[
            TryBlock=(
              Block=[
                LambdaExpression=(
                  Captured=(
                    Id(value="e")
                  ),
                  Params=(),
                  Body=[
                    Id(value="e")
                  ]
                )
              ],
              CatchBlock=(
                CatchParam=(Id(value="e")),
                Block=[
                  Num(value="1")
                ]
              )
            )
          ]
        )
      )
    ]
  )
]
    )"
  );

  // 11. the catch parameter is not visible after the catch block
  BASIC_AST_TEST(
    R"(
      func func1() {
        decl e = 0
        decl a = lambda(p) {
          try {
            1
          } catch (e) {
            1
          }
          lambda() { e }
        }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="e",
        Init=Num(value="0")
      ),
      Decl(
        Name="a",
        Init=LambdaExpression=(
          Captured=(
            Id(value="e")
          ),
          Params=(
            Id(value="p")
          ),
          Body=[
            TryBlock=(
              Block=[
                Num(value="1")
              ],
              CatchBlock=(
                CatchParam=(Id(value="e")),
                Block=[
                  Num(value="1")
                ]
              )
            ),
            LambdaExpression=(
              Captured=(
                Id(value="e")
              ),
              Params=(),
              Body=[
                Id(value="e")
              ]
            )
          ]
        )
      )
    ]
  )
]
    )"
  );

  // 12. the catch parameter shadows an outer variable of the same name
  // HOWEVER, it should still be captured and the runtime decides its value by the runtime lookup by the level.
  BASIC_AST_TEST(
    R"(
      decl e = 0
      decl a = lambda(p) {
        try {
          1
        } catch (e) {
          lambda() { e }
        }
      }
    )",
    R"(
Block=[
  Decl(
    Name="e",
    Init=Num(value="0")
  ),
  Decl(
    Name="a",
    Init=LambdaExpression=(
      Captured=(),
      Params=(
        Id(value="p")
      ),
      Body=[
        TryBlock=(
          Block=[
            Num(value="1")
          ],
          CatchBlock=(
            CatchParam=(Id(value="e")),
            Block=[
              LambdaExpression=(
                Captured=(
                  Id(value="e")
                ),
                Params=(),
                Body=[
                  Id(value="e")
                ]
              )
            ]
          )
        )
      ]
    )
  )
]
    )"
  );

  // 13. two catch blocks with the same parameter name
  BASIC_AST_TEST(
    R"(
      decl a = lambda(p) {
        try {
          1
        } catch (e) {
          lambda() { e }
        }
        try {
          1
        } catch (e) {
          lambda() { e }
        }
      }
    )",
    R"(
Block=[
  Decl(
    Name="a",
    Init=LambdaExpression=(
      Captured=(),
      Params=(
        Id(value="p")
      ),
      Body=[
        TryBlock=(
          Block=[
            Num(value="1")
          ],
          CatchBlock=(
            CatchParam=(Id(value="e")),
            Block=[
              LambdaExpression=(
                Captured=(
                  Id(value="e")
                ),
                Params=(),
                Body=[
                  Id(value="e")
                ]
              )
            ]
          )
        ),
        TryBlock=(
          Block=[
            Num(value="1")
          ],
          CatchBlock=(
            CatchParam=(Id(value="e")),
            Block=[
              LambdaExpression=(
                Captured=(
                  Id(value="e")
                ),
                Params=(),
                Body=[
                  Id(value="e")
                ]
              )
            ]
          )
        )
      ]
    )
  )
]
    )"
  );

  // 14. a decl in a block shadows a parameter of the enclosing lambda
  BASIC_AST_TEST(
    R"(
      decl a = lambda(x) {
        if (1) {
          decl x = 2
          lambda() { x }
        }
      }
    )",
    R"(
Block=[
  Decl(
    Name="a",
    Init=LambdaExpression=(
      Captured=(),
      Params=(
        Id(value="x")
      ),
      Body=[
        ConditionalSequence=[
          IfBlock=(
            Condition=(Num(value="1"))
            Block=[
              Decl(
                Name="x",
                Init=Num(value="2")
              ),
              LambdaExpression=(
                Captured=(
                  Id(value="x")
                ),
                Params=(),
                Body=[
                  Id(value="x")
                ]
              )
            ]
          )
        ]
      ]
    )
  )
]
    )"
  );

  // 15. a decl in a block shadows an outer variable that is also used after the block
  // KEEP IN MIND, it should still be captured and the runtime decides its value by the runtime lookup by the level.
  BASIC_AST_TEST(
    R"(
      func func1() {
        decl d = 0
        decl a = lambda(p) {
          if (1) {
            decl d = 1
            lambda() { d }
          }
          d
        }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="d",
        Init=Num(value="0")
      ),
      Decl(
        Name="a",
        Init=LambdaExpression=(
          Captured=(
            Id(value="d")
          ),
          Params=(
            Id(value="p")
          ),
          Body=[
            ConditionalSequence=[
              IfBlock=(
                Condition=(Num(value="1"))
                Block=[
                  Decl(
                    Name="d",
                    Init=Num(value="1")
                  ),
                  LambdaExpression=(
                    Captured=(
                      Id(value="d")
                    ),
                    Params=(),
                    Body=[
                      Id(value="d")
                    ]
                  )
                ]
              )
            ],
            Id(value="d")
          ]
        )
      )
    ]
  )
]
    )"
  );

  // 16. a lambda parameter shadows a block variable
  BASIC_AST_TEST(
    R"(
      decl a = lambda(p) {
        if (1) {
          decl x = 1
          lambda(x) { x }
        }
      }
    )",
    R"(
Block=[
  Decl(
    Name="a",
    Init=LambdaExpression=(
      Captured=(),
      Params=(
        Id(value="p")
      ),
      Body=[
        ConditionalSequence=[
          IfBlock=(
            Condition=(Num(value="1"))
            Block=[
              Decl(
                Name="x",
                Init=Num(value="1")
              ),
              LambdaExpression=(
                Captured=(),
                Params=(
                  Id(value="x")
                ),
                Body=[
                  Id(value="x")
                ]
              )
            ]
          )
        ]
      ]
    )
  )
]
    )"
  );

  // 17. block variable carried through a middle lambda
  BASIC_AST_TEST(
    R"(
      decl a = lambda(p) {
        if (1) {
          decl m = 1
          lambda() {
            lambda() { m }
          }
        }
      }
    )",
    R"(
Block=[
  Decl(
    Name="a",
    Init=LambdaExpression=(
      Captured=(),
      Params=(
        Id(value="p")
      ),
      Body=[
        ConditionalSequence=[
          IfBlock=(
            Condition=(Num(value="1"))
            Block=[
              Decl(
                Name="m",
                Init=Num(value="1")
              ),
              LambdaExpression=(
                Captured=(
                  Id(value="m")
                ),
                Params=(),
                Body=[
                  LambdaExpression=(
                    Captured=(
                      Id(value="m")
                    ),
                    Params=(),
                    Body=[
                      Id(value="m")
                    ]
                  )
                ]
              )
            ]
          )
        ]
      ]
    )
  )
]
    )"
  );

  // 18. a block variable and an outer variable in one inner lambda: order of first use
  BASIC_AST_TEST(
    R"(
      func func1() {
        decl t = 0
        decl a = lambda(p) {
          while (1) {
            decl b = 1
            lambda() { b; t }
          }
        }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="t",
        Init=Num(value="0")
      ),
      Decl(
        Name="a",
        Init=LambdaExpression=(
          Captured=(
            Id(value="t")
          ),
          Params=(
            Id(value="p")
          ),
          Body=[
            WhileBlock=(
              Condition=(Num(value="1"))
              Block=[
                Decl(
                  Name="b",
                  Init=Num(value="1")
                ),
                LambdaExpression=(
                  Captured=(
                    Id(value="b"),
                    Id(value="t")
                  ),
                  Params=(),
                  Body=[
                    Id(value="b"),
                    Id(value="t")
                  ]
                )
              ]
            )
          ]
        )
      )
    ]
  )
]
    )"
  );

  // 19. while condition uses an outer variable, body declares its own
  BASIC_AST_TEST(
    R"(
      func func1() {
        decl c = 1
        decl a = lambda(p) {
          while (c) {
            decl c = 0
            lambda() { c }
          }
        }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="c",
        Init=Num(value="1")
      ),
      Decl(
        Name="a",
        Init=LambdaExpression=(
          Captured=(
            Id(value="c")
          ),
          Params=(
            Id(value="p")
          ),
          Body=[
            WhileBlock=(
              Condition=(Id(value="c"))
              Block=[
                Decl(
                  Name="c",
                  Init=Num(value="0")
                ),
                LambdaExpression=(
                  Captured=(
                    Id(value="c")
                  ),
                  Params=(),
                  Body=[
                    Id(value="c")
                  ]
                )
              ]
            )
          ]
        )
      )
    ]
  )
]
    )"
  );

  // 20. top level block (no enclosing lambda): if
  BASIC_AST_TEST(
    R"(
      if (1) {
        decl x = 1
        lambda() { x }
      }
    )",
    R"(
Block=[
  ConditionalSequence=[
    IfBlock=(
      Condition=(Num(value="1"))
      Block=[
        Decl(
          Name="x",
          Init=Num(value="1")
        ),
        LambdaExpression=(
          Captured=(
            Id(value="x")
          ),
          Params=(),
          Body=[
            Id(value="x")
          ]
        )
      ]
    )
  ]
]
    )"
  );

  // 21. top level block (no enclosing lambda): while
  BASIC_AST_TEST(
    R"(
      while (1) {
        decl i = 1
        lambda() { i }
      }
    )",
    R"(
Block=[
  WhileBlock=(
    Condition=(Num(value="1"))
    Block=[
      Decl(
        Name="i",
        Init=Num(value="1")
      ),
      LambdaExpression=(
        Captured=(
          Id(value="i")
        ),
        Params=(),
        Body=[
          Id(value="i")
        ]
      )
    ]
  )
]
    )"
  );

  // 22. top level block (no enclosing lambda): catch parameter
  BASIC_AST_TEST(
    R"(
      func func1() {
        decl e = 0
        try {
          1
        } catch (e) {
          lambda() { e }
        }
        lambda() { e }
      }
    )",
    R"(
Block=[
  FuncDef=(
    Name="func1",
    Params=(),
    Body=[
      Decl(
        Name="e",
        Init=Num(value="0")
      ),
      TryBlock=(
        Block=[
          Num(value="1")
        ],
        CatchBlock=(
          CatchParam=(Id(value="e")),
          Block=[
            LambdaExpression=(
              Captured=(
                Id(value="e")
              ),
              Params=(),
              Body=[
                Id(value="e")
              ]
            )
          ]
        )
      ),
      LambdaExpression=(
        Captured=(
          Id(value="e")
        ),
        Params=(),
        Body=[
          Id(value="e")
        ]
      )
    ]
  )
]
    )"
  );


  // Lambda Captures itself from the decl OK
  // Lambda Recursion use case
  // HOWEVER, This won't work due to the decl keyword declaring from right to left
  /*
  BASIC_AST_TEST(
    R"(
      decl a = lambda(p) {
          return a
      }
    )",
    R"(
Block=[
  Decl(
    Name="a",
    Init=LambdaExpression=(
      Captured=(
        Id(value="a")
      ),
      Params=(
        Id(value="p")
      ),
      Body=[
        Return(
          expr=Id(value="a")
        )
      ]
    )
  )
]
    )"
  );
  */

  }

    }

  }


  TEST_BLOCK("Hash Table Expressions") {

  BASIC_AST_TEST(
    R"(
      {1: 2}
    )",
    R"(
Block=[
  HashTableExpr(
    Keys=(
      Num(value="1")
    ), 
    Values=(
      Num(value="2")
    )
]
    )"
  );
     BASIC_AST_TEST(
    R"(
      {1: 2,}
    )",
    R"(
Block=[
  HashTableExpr(
    Keys=(
      Num(value="1")
    ), 
    Values=(
      Num(value="2")
    )
]
    )"
  );

  BASIC_AST_TEST(
    R"(
      {1: 2, "A": 1 + 1}
    )",
    R"(
Block=[
  HashTableExpr(
    Keys=(
      Num(value="1"),
      String(value="A")
    ), 
    Values=(
      Num(value="2"),
      Add(
        left=Num(value="1"), 
        right=Num(value="1")
      )
    )
]
    )"
  );
     

  }


  TEST_BLOCK("If/Else Chain/Branches") {

  BASIC_AST_TEST(
    R"(
        if(1) {
        } else if(2) {
        } else {
        }
    )",
    R"(
Block=[
  ConditionalSequence=[
    IfBlock=(
      Condition=(Num(value="1"))
      Block=[]
    ),
    ElseIfBlock=(
      Condition=(Num(value="2"))
      Block=[]
    ),
    ElseBlock=(
      Block=[]
    )
  ]
]
    )"
  );

  BASIC_AST_TEST(
    R"(
        if(1) {
        } else if(2) {
        } else if(3) {
        } else {
        }
    )",
    R"(
Block=[
  ConditionalSequence=[
    IfBlock=(
      Condition=(Num(value="1"))
      Block=[]
    ),
    ElseIfBlock=(
      Condition=(Num(value="2"))
      Block=[]
    ),
    ElseIfBlock=(
      Condition=(Num(value="3"))
      Block=[]
    ),
    ElseBlock=(
      Block=[]
    )
  ]
]
    )"
  );

  BASIC_AST_TEST(
    R"(
        if(1) {
        } else if(2) {
        }
    )",
    R"(
Block=[
  ConditionalSequence=[
    IfBlock=(
      Condition=(Num(value="1"))
      Block=[]
    ),
    ElseIfBlock=(
      Condition=(Num(value="2"))
      Block=[]
    )
  ]
]
    )"
  );

  // No Else in the chain
  BASIC_AST_TEST(
    R"(
        if(1) {
        } else if(2) {
        } else if(3) {
        }
    )",
    R"(
Block=[
  ConditionalSequence=[
    IfBlock=(
      Condition=(Num(value="1"))
      Block=[]
    ),
    ElseIfBlock=(
      Condition=(Num(value="2"))
      Block=[]
    ),
    ElseIfBlock=(
      Condition=(Num(value="3"))
      Block=[]
    )
  ]
]
    )"
  );

  // If/Else
  BASIC_AST_TEST(
    R"(
        if(1) {
        } else {
        }
    )",
    R"(
Block=[
  ConditionalSequence=[
    IfBlock=(
      Condition=(Num(value="1"))
      Block=[]
    ),
    ElseBlock=(
      Block=[]
    )
  ]
]
    )"
  );

  // Nested
  BASIC_AST_TEST(
    R"(
        if(1) {
        } else {
          if(1) {
          } else if(2) {
          } else if(3) {
          } else {
            1 + 1
          }
        }
    )",
    R"(
Block=[
  ConditionalSequence=[
    IfBlock=(
      Condition=(Num(value="1"))
      Block=[]
    ),
    ElseBlock=(
      Block=[
        ConditionalSequence=[
          IfBlock=(
            Condition=(Num(value="1"))
            Block=[]
          ),
          ElseIfBlock=(
            Condition=(Num(value="2"))
            Block=[]
          ),
          ElseIfBlock=(
            Condition=(Num(value="3"))
            Block=[]
          ),
          ElseBlock=(
            Block=[
              Add(
                left=Num(value="1"), 
                right=Num(value="1")
              )
            ]
          )
        ]
      ]
    )
  ]
]
    )"
  );


  }



  TEST_BLOCK("Array Expression OK") {


  BASIC_AST_TEST(
    R"(
    [1, 2, 3, 4]

    )",
    R"(
Block=[
  ArrayExpr(
    Values=(
      Num(value="1"),
      Num(value="2"),
      Num(value="3"),
      Num(value="4")
    )
]
    )"
  );



  }





  /*
TEST_BLOCK("Parser | Truncation") {

  // any valid programs; bigger and more varied is better
  const std::vector<std::string> programs = {
    R"(
      func f(a, b) {
        return a + b
      }
      decl s = "aaa\\\"" 
      decl arr = array(1, 2)
      arr[0] = f(1, 2) && (s || 3)
      while (arr[0] < 10) {
        arr[0] = arr[0] + 1
        if (arr[0] == 5) { continue }
        try { throw "x" } catch(e) { break }
      }
    )",
  };

  UniquePtr<Context> shrd_context = makeUniqueContext();
  Context *main_context = obj_cast<Context *>(shrd_context.get());
  setUpContext(main_context);

  for (const std::string& program : programs) {
    for (size_t n = 0; n <= program.size(); n++) {
      const std::string prefix = program.substr(0, n);

      // std::cout << "prefix: " << prefix << std::endl;

      auto start = std::chrono::steady_clock::now();

      AstGenerator ast_generator;
      NodeParser node_parser;
      ast_generator.attach_context(main_context);
      ast_generator.set_source(prefix.c_str());

      SmartASTNode root = ast_generator.parse();
      node_parser.node_to_string(root); // must not crash

      auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start).count();

      // slow means a loop or exponential backtracking, even if it finishes
      assertm(("Prefix took too long: " + escaped(prefix)).c_str(), ms < 1000);
    }
  }
}
  */

  return 0;

}