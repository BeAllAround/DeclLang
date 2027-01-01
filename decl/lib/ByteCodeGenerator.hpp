#ifndef HEADER_DECL_BYTE_CODE_GENERATOR // OR #pragma once

#define HEADER_DECL_BYTE_CODE_GENERATOR

#include <iostream>
#include <string>
#include <vector>

#include <cassert>

#define DECL_COMPILER_VERBOSE

#define DECL_LOG_INFO

#include <decl/lib/Utility.hpp>

#include <decl/lib/AstParser.hpp>

using namespace AstParser;

namespace ByteCodeGenerator {

  // TODO: WHAT TYPE SHOULD THE BYTE OFFSET BE?
  using offset_type = size_t;

  struct Instruction;
  using ByteCodePtr = Instruction*;

  enum class InstructionOpCode {
    LoadVar,
    LoadGlobalVar,
    LoadNumConst,
    LoadStrConst,

    LoadTrueConst,
    LoadFalseConst,
    LoadNullConst,

    // Operants
    Add,
    Multiply,
    Divide,
    Subtract,

    // Unary operators
    LogicalNot,


    // USED AT THE START OF EACH SECTION SO THAT THE "assert(jump_to != 0)" rule goes
    // But, however, technically, jump_to CAN BE A ZERO and can jump to zero, which would be the ByteCodeSection::get_start_of_bytecode()
    // Plus, we would have one instruction less.
    // TODO: Get rid of "Resume" at some point once we have the extensive test coverage
    Resume,


    Call,


    NO_OP,

    Pop_Top,


    Return,

    Assign,
    GlobalAssign,

    SumAssign,
    GlobalSumAssign,

    Decl,

    EqualsTo,
    NotEqualTo,

    LessThan,

    LessThanEqualTo,

    GreaterThan,
    GreaterThanEqualTo,

    JUMP, // General/Any purpose JUMP Instruction when needed - given all the items are popped off the stack leading up to this jump.

    JUMP_IF_FALSE,

    START_IF_BLOCK,
    END_IF_BLOCK,


    START_ELSE_IF_BLOCK,
    END_ELSE_IF_BLOCK,

    START_ELSE_BLOCK,
    END_ELSE_BLOCK,

    LEAVE_BRANCH_AND_CLEAN_UP,

    // START: While loop
    START_WHILE_BLOCK,
    END_WHILE_BLOCK,

    JUMP_WHILE_IF_FALSE,

    JUMP_BACKWARDS,
    BREAK,
    CONTINUE,
    // END: While loop

    // Member/Attribute Access and Store
    GET_MEMBER,
    STORE_MEMBER,

    LOAD_MEMBER_ID,

    // Subscript Access and Store
    GET_SUBSCRIPT,
    STORE_SUBSCRIPT,


    // START: Try/Catch Block

    START_TRY_BLOCK,
    END_TRY_BLOCK,

    TRY_NO_THROW_JUMP, // At the end of the try statement to jump to END_TRY_BLOCK
    START_CATCH_BLOCK,
    END_CATCH_BLOCK,

    THROW,

    // END: Try/Catch Block


    COPY, // This operation pushes the top value of the stack onto the stack. That is why it is a copy.


    POP_JUMP_IF_TRUE, // Logical OR 
    POP_JUMP_IF_FALSE, // Logical AND

    TERNARY_JUMP_IF_FALSE, // logical_or ? assignment_expr : assignment_expr


    MAKE_LAMBDA,
    CaptureVar,

    MAKE_HASH_TABLE_EXPR,
    MAKE_ARRAY_EXPR,

    Invalid,
  };


  const char* opCodeToReadable(InstructionOpCode op_code) {
    switch(op_code) {
      case InstructionOpCode::LoadVar: {
        return "LoadVar";
      }
      case InstructionOpCode::LoadGlobalVar: {
        return "LoadGlobalVar";
      }
      case InstructionOpCode::LoadNumConst: {
        return "LoadNumConst";
      }
      case InstructionOpCode::LoadStrConst: {
        return "LoadStrConst";
      }

      case InstructionOpCode::LoadTrueConst: {
        return "LoadTrueConst";
      }

      case InstructionOpCode::LoadFalseConst: {
        return "LoadFalseConst";
      }

      case InstructionOpCode::LoadNullConst: {
        return "LoadNullConst";
      }

      case InstructionOpCode::Add: {
        return "Add";
      }

      case InstructionOpCode::Multiply: {
        return "Multiply";
      }
      case InstructionOpCode::Divide: {
        return "Divide";
      }

      case InstructionOpCode::Resume: {
        return "Resume";
      }

      case InstructionOpCode::Return: {
        return "Return";
      }
      case InstructionOpCode::Call: {
        return "Call";
      }
      case InstructionOpCode::Pop_Top: {
        return "Pop_Top";
      }
      case InstructionOpCode::Assign: {
        return "Assign";
      }
      case InstructionOpCode::GlobalAssign: {
        return "GlobalAssign";
      }
      case InstructionOpCode::SumAssign: {
        return "SumAssign";
      }
      case InstructionOpCode::GlobalSumAssign: {
        return "GlobalSumAssign";
      }
      case InstructionOpCode::Decl: {
        return "Decl";
      }

      case InstructionOpCode::EqualsTo: {
        return "EqualsTo";
      }

      case InstructionOpCode::NotEqualTo: {
        return "NotEqualTo";
      }
      case InstructionOpCode::LessThan: {
        return "LessThan";
      }
      case InstructionOpCode::LessThanEqualTo: {
        return "LessThanEqualTo";
      }

      case InstructionOpCode::GreaterThan: {
        return "GreaterThan";
      }
      case InstructionOpCode::GreaterThanEqualTo: {
        return "GreaterThanEqualTo";
      }

      case InstructionOpCode::Subtract: {
        return "Subtract";
      }

      case InstructionOpCode::JUMP_BACKWARDS: {
        return "JUMP_BACKWARDS";
      }

      case InstructionOpCode::JUMP_IF_FALSE: {
        return "JUMP_IF_FALSE";
      }

      case InstructionOpCode::JUMP_WHILE_IF_FALSE: {
        return "JUMP_WHILE_IF_FALSE";
      }

      case InstructionOpCode::START_IF_BLOCK: {
        return "START_IF_BLOCK";
      }
      case InstructionOpCode::END_IF_BLOCK: {
        return "END_IF_BLOCK";
      }

      case InstructionOpCode::START_ELSE_IF_BLOCK: {
        return "START_ELSE_IF_BLOCK";
      }

      case InstructionOpCode::END_ELSE_IF_BLOCK: {
        return "END_ELSE_IF_BLOCK";
      }

      case InstructionOpCode::START_ELSE_BLOCK: {
        return "START_ELSE_BLOCK";
      }

      case InstructionOpCode::END_ELSE_BLOCK: {
        return "END_ELSE_BLOCK";
      }

      case InstructionOpCode::START_WHILE_BLOCK: {
        return "START_WHILE_BLOCK";
      }
      case InstructionOpCode::END_WHILE_BLOCK: {
        return "END_WHILE_BLOCK";
      }

      case InstructionOpCode::THROW: {
        return "THROW";
      }

      case InstructionOpCode::START_TRY_BLOCK: {
        return "START_TRY_BLOCK";
      }

      case InstructionOpCode::END_TRY_BLOCK: {
        return "END_TRY_BLOCK";
      }
      case InstructionOpCode::TRY_NO_THROW_JUMP: {
        return "TRY_NO_THROW_JUMP";
      }

      case InstructionOpCode::START_CATCH_BLOCK: {
        return "START_CATCH_BLOCK";
      }
      case InstructionOpCode::END_CATCH_BLOCK: {
        return "END_CATCH_BLOCK";
      }


      case InstructionOpCode::BREAK: {
        return "BREAK";
      }
      case InstructionOpCode::CONTINUE: {
        return "CONTINUE";
      }

      case InstructionOpCode::COPY: {
        return  "COPY";
      }

      case InstructionOpCode::POP_JUMP_IF_TRUE: {
        return "POP_JUMP_IF_TRUE";
      }
      case InstructionOpCode::POP_JUMP_IF_FALSE: {
        return "POP_JUMP_IF_FALSE";

      }

      case InstructionOpCode::GET_MEMBER: {
        return "GET_MEMBER";
      }
      case InstructionOpCode::STORE_MEMBER: {
        return "STORE_MEMBER";
      }
      case InstructionOpCode::LOAD_MEMBER_ID: {
        return "LOAD_MEMBER_ID";
      }

      case InstructionOpCode::GET_SUBSCRIPT: {
        return "GET_SUBSCRIPT";
      }
      case InstructionOpCode::STORE_SUBSCRIPT: {
        return "STORE_SUBSCRIPT";
      }

      case InstructionOpCode::LogicalNot: {
        return "LogicalNot";
      }

      case InstructionOpCode::TERNARY_JUMP_IF_FALSE: {
        return "TERNARY_JUMP_IF_FALSE";
      }

      case InstructionOpCode::MAKE_LAMBDA: {
        return "MAKE_LAMBDA";
      }


      case InstructionOpCode::JUMP: {
        return "JUMP";
      }

      case InstructionOpCode::CaptureVar: {
        return "CaptureVar";
      }

      case InstructionOpCode::MAKE_HASH_TABLE_EXPR: {
        return "MAKE_HASH_TABLE_EXPR";
      }

      case InstructionOpCode::MAKE_ARRAY_EXPR: {
        return "MAKE_ARRAY_EXPR";
      }

      case InstructionOpCode::LEAVE_BRANCH_AND_CLEAN_UP: {
        return "LEAVE_BRANCH_AND_CLEAN_UP";
      }


      default: {
        return ""; // nullptr
      }
    };
  }


  struct Instruction {

    InstructionOpCode code {InstructionOpCode::Invalid};
    offset_type offset {0};

    // TODO: Rearrange from largest to smallest
    offset_type jump_to {0};

    /*
    Value val; // TODO: Value Maybe? if absolutely indispensable.
    */
    // NOTE: Prefer ASTNode as it already consists of all the (const) literal values needed - parsed and acquired at compile time. E.g. CONST_NUM, CONST_ID, CONST_STRING, etc.
    ASTNode* ast_node {nullptr};


    Instruction() = default;

    Instruction(InstructionOpCode code, offset_type offset) : code {code}, offset{offset} {}


    void set_ast_node(ASTNode* ast_to_set) {
      ast_node = ast_to_set;
    }

    // Much simpler than node_parser->node_to_string()
    // Used to diplay primitive nodes such as CONST_NUM, CONST_ID, ETC. in their "flat" form as opposed to nested.
    std::string stringify_op(ASTNode* node) {

      // The instruction type takes priority
      if(
        code == InstructionOpCode::JUMP_IF_FALSE ||
        code == InstructionOpCode::POP_JUMP_IF_TRUE ||
        code == InstructionOpCode::POP_JUMP_IF_FALSE ||
        code == InstructionOpCode::JUMP_BACKWARDS  ||
        code == InstructionOpCode::JUMP_WHILE_IF_FALSE ||
        code == InstructionOpCode::TRY_NO_THROW_JUMP   ||
        code == InstructionOpCode::TERNARY_JUMP_IF_FALSE ||
        code == InstructionOpCode::LEAVE_BRANCH_AND_CLEAN_UP ||
        code == InstructionOpCode::JUMP
      ) {
        return "(jump to " + std::to_string(jump_to) + ")";

      }

      if(code == InstructionOpCode::LoadStrConst) {
        NodeString* node_str = node_cast<NodeString*> (node);

        return escaped(node_str->str_val);
      }

      if(
        code == InstructionOpCode::START_WHILE_BLOCK
      ) {
        return "(ends at " + std::to_string(jump_to) + ")";
      }

      if(code == InstructionOpCode::START_TRY_BLOCK) {
        return "(caught at " + std::to_string(jump_to) + ")";
      }

      if(code == InstructionOpCode::LoadTrueConst) {
        return "(true)";
      }

      if(code == InstructionOpCode::LoadFalseConst) {
        return "(false)";
      }

      if(code == InstructionOpCode::LoadNullConst) {
        return "(null)";
      }


      if(code == InstructionOpCode::START_CATCH_BLOCK && node != nullptr) {
        NodeCatchBlock* catch_node = node_cast<NodeCatchBlock*> (node);

        NodeId* node_id = node_cast<NodeId*> (catch_node->catch_param_id.get());

        return "(" + node_id->token.get_val() + ")";

      }

      if(ast_node == nullptr) {
        return "";
      }

      NodeType type = node->node_type;

      switch(type) {
        case NodeType::CONST_ID: {
          NodeId* node_id = node_cast<NodeId*>(node);
          return node_id->token.get_val();
        }
        case NodeType::CONST_NUM: {
          NodeNum* node_num = node_cast<NodeNum*>(node);
          return node_num->token.get_val();
        }
        case NodeType::OP_ASSIGNMENT: {
          NodeAssignment* node_assignment = node_cast<NodeAssignment*>(node);

          assert(
            node_assignment->left.get()->node_type ==
            NodeType::CONST_ID
          );

          return "(" + 
                  node_assignment->left.get()->token.get_val()
                +")";

        }
        case NodeType::DECL: {
          NodeDecl* node_decl = node_cast<NodeDecl*>(node);

          return "decl(" + node_decl->decl_name + ")";
        }

        case NodeType::LAMBDA: {
          NodeLambdaExpression* node_lambda = node_cast<NodeLambdaExpression*>(node);

          return "lambda at (" + node_lambda->name + ")";
        }
        case NodeType::OP_EQUAL_TO: {
          return "(==)";
        }
        default: {
          break;
        }
      }

      return "";
    }

    std::string to_string_readable() {
      const size_t max_width = 60; // Note: It must be an even number
      std::string offset_string = std::to_string(offset);


      // For a dynamic formatting, we need to know the maximum offset of a byte array - the same goes for the op_code but we already know the maximum length of a readable opCode given the opCodeToReadable function above.
      std::string left_padding = repeat_string(
        " ",
        (max_width/2) - offset_string.size()
      );

      std::string op_code = opCodeToReadable(code);

      int center_padding_width = (max_width/2) - op_code.size();

      std::string center_padding = repeat_string(
        " ",
        center_padding_width < 0 ? 10 : center_padding_width
      );

      std::string node_str = stringify_op(ast_node);

      return left_padding + std::to_string(offset) + " " + op_code + center_padding + node_str;
    }

  };


  /*
  // UNUSED
  class ByteCode {
    public:

    Instruction instruction;

    ByteCode() = default;

  };
  */

  struct ByteCodeEntry {

    /*
    size_t jump_to {0};

    ByteCodeEntry() = default;


    ByteCodeEntry(size_t jump_to) : jump_to {jump_to} {}
    */

  };

  /*
  // Assigned to Names (Lvalue-like targets): When you assign an expression to a variable (x = a + b), an instruction like STORE_FAST or STORE_NAME pops the top pointer off the stack and binds it to the variable's slot or namespace dictionary.
  // The above is also the case for the instruction like Return that pops off the stack and pushes it onto the stack of the caller.
  // Explicitly Discarded (POP_TOP) (For expressions): If an expression is evaluated solely for its side effects (like calling print("hi") or writing a standalone a + b statement without assigning it), the compiler emits a POP_TOP instruction. This pops the unused return pointer off the stack and decrements its reference count so it can be garbage-collected.
  */

  // Used for expressions, const (vars), and literals
  // Once a const var or literal become a part of an expression (the same criteria goes for nested expressions), there is no POP_TOP - unless the expression is evaluated at the TOP LEVEL OF A CODE BLOCK/SCOPE
  // This criteria is acceptable due to the way stack machine pops() and pushes() ending up with the last evaluated value at the top of the stack
  // SANITY CHECK: Stack should always "assert" to the lenght of 0 (should be empty) once the program has been fully evaluated (executed).
  #define IF_DISCARD_EXPR  if(discard_expr) { \
              bytecode.push_back(             \
                Instruction(                  \
                  InstructionOpCode::Pop_Top, \
                  bytecode.size()             \
                )                             \
              );                              \
            }                                 \

  
  struct ByteCodeSection;

  template<class K, class V>
  using segment_table = std::unordered_map<K, V>;


  using ByteCodeBuffer = std::vector<Instruction>;
  using ProgramSegment = segment_table<std::string, ByteCodeSection>;

  enum class ByteCodeSectionType{
    MAIN,
    FUNC,
    LAMBDA,
  };

  // Implicit Move Generation
  struct ByteCodeSection {

    std::string section_name;

    // Buffer of fixed-size instruction structs
    ByteCodeBuffer bytecode;

    ByteCodeSectionType type;

    ASTNode* ast_node {nullptr}; // TODO: REFACTOR? Instruction also declares ASTNode* ast_node - the only refactor I can think of is pushing a dummy instruction onto the top of the ByteCodeBuffer instance

    ByteCodeSection() = default;

    ByteCodeSection(const std::string& section_name, ByteCodeBuffer&& bytecode, ByteCodeSectionType type) 
      : section_name{section_name}, bytecode{std::move(bytecode)}, type {type} {}

    ByteCodePtr get_start_of_bytecode() {
      return bytecode.data() + 0;
    }

    ByteCodePtr get_end_of_bytecode() {
      return bytecode.data() + bytecode.size();
    }

    void set_ast_node(ASTNode* ast_node) {
      this->ast_node = ast_node;
    }

  };

  class Generator {
    public:
      ProgramSegment program_segment;
      std::string current_program_segment {"main"};

      size_t lambda_suffix {0};

      Context* context { nullptr };

      Generator() = default;


      void attach_context(Context* context) {
        assert(context != nullptr);

        this->context = context;
      }

      std::string generate_lambda_name() {
        return "lambda_" + std::to_string(lambda_suffix++);
      }

      // evaluateProgramNode means that we are evaluting the entire program - not a single expression or similar
      ByteCodeEntry generateProgram(const SmartASTNode& node) {
        // Main Program Segment

        current_program_segment = "main";

        ByteCodeBuffer bytecode = ByteCodeBuffer();

        bytecode.push_back(
          Instruction(
            InstructionOpCode::Resume,
            bytecode.size()
          )
        );

        program_segment[current_program_segment] = ByteCodeSection(
          "main",
          std::move(bytecode),
          ByteCodeSectionType::MAIN
        );




        return generateByteCode(node.get(), true);
      }

      ByteCodeEntry generateByteCode(ASTNode* node, bool discard_expr) {

        ByteCodeBuffer& bytecode = program_segment[current_program_segment].bytecode;

        NodeType t = node->node_type;

        switch(t) {

          case NodeType::FUNCTION: {

            NodeFunction* node_func = node_cast<NodeFunction* >(node);


            // RESUME 0
            ByteCodeBuffer section_bytecode = ByteCodeBuffer();

            section_bytecode.push_back(
              Instruction(
                InstructionOpCode::Resume,
                section_bytecode.size()
              )
            );
            // RESUME 0

            ByteCodeSection bytecodesection = ByteCodeSection(
              node_func->function_name,
              std::move(section_bytecode),
              ByteCodeSectionType::FUNC
            );

            bytecodesection.set_ast_node(node_func);

            program_segment[node_func->function_name] = std::move(bytecodesection);


            // Save the previous segment as a tmp so that we can reset it back to the current section of the bytecode generation.
            // This solution is built as to to work recursively so that we can implement lambdas :)
            std::string previous_segment = current_program_segment;

            current_program_segment = node_func->function_name;

            ListType* body = node_cast<ListType*>(node_func->body.get());


            for(auto start = body->begin(); start != body->end(); start++) {
              generateByteCode(start->get(), true);
            }

            current_program_segment = previous_segment; // Reset to the previous segment

            return ByteCodeEntry();
          }

          case NodeType::RETURN: {
            NodeReturn *node_return = node_cast<NodeReturn *>(node);

            ByteCodeEntry result = generateByteCode(node_return->expression.get(), false);

            // Offset is just the instruction index in our case since we are using the buffer of fixed-size instruction structs
            // Note that these indexes are zero-based too. That is why we are getting the bytecode.size() before the bytecode.push_back

            offset_type offset = bytecode.size();

            bytecode.push_back(
              Instruction(
                InstructionOpCode::Return,
                offset
              )
            );

            // Discarding the value not needed here

            return result;
          }

          // START: BLOCKS
          case NodeType::BLOCK: {
            NodeBlock* node_block = node_cast<NodeBlock*>(node);

            size_t block_size = node_block->block_size();

            if(block_size == 0) {
              return ByteCodeEntry();
            }

            for(size_t i = 0; i < block_size - 1; i++) {
              ByteCodeEntry result = generateByteCode(
                node_block->at(i).get(), true
              );
            }

            // NOTE: INSTEAD OF DOING:
            // Value result;
            // for (...)  {
            //  result = eval(...)
            // }
            // return result;
            // DO THE FOLLOWING (with block_size-1) AS THE ABOVE IS THE UNNECESARY MOVE ASSIGNMENT

            ByteCodeEntry result = generateByteCode(
              node_block->at(block_size - 1).get(), true
            );

            return result;

          }

          case NodeType::CONDITIONAL_SEQUENCE: {

            NodeConditionalSequence* conditional_seq = node_cast<NodeConditionalSequence*>(node);
            
            ListType* seq_list = conditional_seq->body.get();

            std::vector<size_t> leave_branch_indexes;

            assert(seq_list->size() != 0);

            // Note that the conditional sequence always starts with the if statement
            for(size_t i = 0; i < seq_list->size(); i++) {

              ASTNode* node_conditional_block = seq_list->at(i).get();

              if(node_conditional_block->node_type == NodeType::IF_BLOCK) {

                // NodeType type = node_conditional_block->node_type;

                NodeIfBlock* node_if_block = node_cast<NodeIfBlock*>(node_conditional_block);

                ListType* body_list = node_if_block->body.get();



                /* The most efficient order would be:
                  CONDITION
                  JUMP_IF_FALSE
                  START_IF_BLOCK
                  BUT this poses other issues with END_IF_BLOCK so we need to jump OVER it.
                */

                // TODO: Scope should be pushed onto the top after the condition bytecode
                // This generates more efficient code in terms of the lookup of variables that are part of the condition.
                // That way, we are not adding extra level-up to look up variables from.
                bytecode.push_back(Instruction(
                    InstructionOpCode::START_IF_BLOCK,
                    bytecode.size()
                  )
                );

                // Generate Bytecode for the if condition
                generateByteCode(
                  node_if_block->condition.get(),
                  false
                );

                offset_type offset = bytecode.size();

                Instruction instr = Instruction(
                  InstructionOpCode::JUMP_IF_FALSE,
                  offset
                );

                bytecode.push_back(
                  std::move(instr)
                );

                // The reason why we cannot grab the instr pointer is due to the bytecode buffer reallocation and resulting in UB.
                // MUST USE the size_t instruction index
                // size_t jump_if_false_instr_index = bytecode.size() - 1; // Just pushed back

                size_t jump_to_index = bytecode.size() - 1;

                for(size_t block_i = 0; block_i < body_list->size(); block_i++) {
                  generateByteCode(
                    body_list->at(block_i).get(),
                    true // Considered another scope/block at this point
                  );
                }

                Instruction leave_branch = Instruction(
                  InstructionOpCode::LEAVE_BRANCH_AND_CLEAN_UP,
                  bytecode.size()
                );

                size_t leave_branch_inx = bytecode.size();

                leave_branch_indexes.push_back(leave_branch_inx);


                bytecode.push_back(
                  std::move(leave_branch)
                );

                bytecode.at(jump_to_index).jump_to = bytecode.size(); // Jumping to END_BLOCK essentially

                bytecode.push_back(Instruction(
                    InstructionOpCode::END_IF_BLOCK,
                    bytecode.size()
                  )
                );

              }

              if(node_conditional_block->node_type == NodeType::ELSE_IF_BLOCK) {

                // NodeType type = node_conditional_block->node_type;

                NodeElseIfBlock* node_if_block = node_cast<NodeElseIfBlock*>(node_conditional_block);

                ListType* body_list = node_if_block->body.get();


                // TODO: Scope should be pushed onto the top after the condition bytecode
                // This generates more efficient code in terms of the lookup of variables that are part of the condition.
                // That way, we are not adding extra level-up to look up variables from.
                bytecode.push_back(Instruction(
                    InstructionOpCode::START_ELSE_IF_BLOCK,
                    bytecode.size()
                  )
                );

                // Generate Bytecode for the if condition
                generateByteCode(
                  node_if_block->condition.get(),
                  false
                );

                offset_type offset = bytecode.size();

                Instruction instr = Instruction(
                  InstructionOpCode::JUMP_IF_FALSE,
                  offset
                );

                bytecode.push_back(
                  std::move(instr)
                );

                // The reason why we cannot grab the instr pointer is due to the bytecode buffer reallocation and resulting in UB.
                // MUST USE the size_t instruction index
                // size_t jump_if_false_instr_index = bytecode.size() - 1; // Just pushed back

                size_t jump_to_index = bytecode.size() - 1;

                for(size_t block_i = 0; block_i < body_list->size(); block_i++) {
                  generateByteCode(
                    body_list->at(block_i).get(),
                    true // Considered another scope/block at this point
                  );
                }

                Instruction leave_branch = Instruction(
                  InstructionOpCode::LEAVE_BRANCH_AND_CLEAN_UP,
                  bytecode.size()
                );

                size_t leave_branch_inx = bytecode.size();

                leave_branch_indexes.push_back(leave_branch_inx);


                bytecode.push_back(
                  std::move(leave_branch)
                );

                bytecode.at(jump_to_index).jump_to = bytecode.size(); // Jumping to END_BLOCK essentially

                bytecode.push_back(Instruction(
                    InstructionOpCode::END_ELSE_IF_BLOCK,
                    bytecode.size()
                  )
                );

              }

              if(node_conditional_block->node_type == NodeType::ELSE_BLOCK) {

                // NodeType type = node_conditional_block->node_type;

                NodeElseBlock* node_else_block = node_cast<NodeElseBlock*>(node_conditional_block);

                ListType* body_list = node_else_block->body.get();


                // TODO: Scope should be pushed onto the top after the condition bytecode
                // This generates more efficient code in terms of the lookup of variables that are part of the condition.
                // That way, we are not adding extra level-up to look up variables from.
                bytecode.push_back(Instruction(
                    InstructionOpCode::START_ELSE_BLOCK,
                    bytecode.size()
                  )
                );


                for(size_t block_i = 0; block_i < body_list->size(); block_i++) {
                  generateByteCode(
                    body_list->at(block_i).get(),
                    true // Considered another scope/block at this point
                  );
                }

                bytecode.push_back(Instruction(
                    InstructionOpCode::END_ELSE_BLOCK,
                    bytecode.size()
                  )
                );

              }

            }

            // If any of the branches' conditions evalutes to true, jump over the end of the entire branch
            for(size_t leave_branch_inx : leave_branch_indexes) {
              bytecode.at(leave_branch_inx).jump_to = bytecode.size();
            }

            return ByteCodeEntry();
          }

          case NodeType::WHILE_BLOCK: {
            NodeWhileBlock* node_while_block = node_cast<NodeWhileBlock*> (node);

            ListType* block_list = node_while_block->body.get();



            size_t backwards_jump_to = bytecode.size();

            size_t start_while_block_instr_index = bytecode.size();

            // TODO: Consider optimizing this at some point since the condition will be interpreted more efficiently at runtime due to the variable look + START_WHILE_BLOCK
            // That way, we are not adding extra level-up to look up variables from.
            bytecode.push_back(Instruction(
                InstructionOpCode::START_WHILE_BLOCK,
                bytecode.size()
              )
            );

            generateByteCode(
              node_while_block->condition.get(),
              false
            );

            Instruction instr = Instruction(
              InstructionOpCode::JUMP_WHILE_IF_FALSE,
              bytecode.size()
            );

            instr.set_ast_node(node_while_block);

            bytecode.push_back(
              std::move(instr)
            );

            size_t jump_if_false_instr_index = bytecode.size() - 1;

            for(size_t i = 0; i < block_list->size(); i++) {
              generateByteCode(
                block_list->at(i).get(),
                true
              );
            }

            bytecode.push_back(Instruction(
                InstructionOpCode::END_WHILE_BLOCK,
                bytecode.size()
              )
            ); 

            Instruction jump_backwards_instr = Instruction(
              InstructionOpCode::JUMP_BACKWARDS,
              bytecode.size()
            );

            jump_backwards_instr.jump_to = backwards_jump_to;

            bytecode.push_back(
              std::move(jump_backwards_instr)
            );


            bytecode.at(jump_if_false_instr_index).jump_to = bytecode.size();


            bytecode.at(start_while_block_instr_index).jump_to = bytecode.size();

            bytecode.push_back(Instruction(
                InstructionOpCode::END_WHILE_BLOCK,
                bytecode.size()
              )
            );


            break;
          }

          case NodeType::BREAK: {
            bytecode.push_back(Instruction(
              InstructionOpCode::BREAK,
              bytecode.size()
            ));

            return ByteCodeEntry();
          }

          case NodeType::CONTINUE: {
            bytecode.push_back(Instruction(
              InstructionOpCode::CONTINUE,
              bytecode.size()
            ));

            return ByteCodeEntry();
          }

          // END: BLOCKS

          // START: TRY/CATCH BLOCK

          case NodeType::THROW: {

            NodeThrow* throw_node = node_cast<NodeThrow*> (node);

            generateByteCode(
              throw_node->expression.get(),
              false
            );


            Instruction throw_instr = Instruction(
              InstructionOpCode::THROW,
              bytecode.size()
            );

            throw_instr.set_ast_node(throw_node);

            bytecode.push_back(
              std::move(throw_instr)
            );

            // There is no discarding the throw keyword and its expression since that is an exception (special case) where the VM handles its expression and pops it off
            return ByteCodeEntry();
          }


          case NodeType::TRY_CATCH_BLOCK: {
            NodeTryCatchBlock* try_catch_node = node_cast<NodeTryCatchBlock*> (node);

            Instruction start_try_block_instr = Instruction(
              InstructionOpCode::START_TRY_BLOCK,
              bytecode.size()
            );

            size_t start_try_block_instr_index = bytecode.size();

            bytecode.push_back(
              std::move(start_try_block_instr)
            );

            ListType* try_body_list = try_catch_node->body.get();

            for(auto start = try_body_list->begin(); start != try_body_list->end(); start++)  {
              generateByteCode(
                start->get(),
                true
              );
            }


            bytecode.push_back(
              Instruction(
                InstructionOpCode::END_TRY_BLOCK,
                bytecode.size()
              )
            );

            Instruction no_try_throw_jump_instr = Instruction(
              InstructionOpCode::TRY_NO_THROW_JUMP,
              bytecode.size()
            );

            size_t no_try_throw_jump_instr_index = bytecode.size();

            bytecode.push_back(
              std::move(no_try_throw_jump_instr)
            );

            NodeCatchBlock* catch_node = node_cast<NodeCatchBlock*> (try_catch_node->catch_block.get());

            Instruction start_catch_block_instr = Instruction(
              InstructionOpCode::START_CATCH_BLOCK,
              bytecode.size()
            );

            start_catch_block_instr.set_ast_node(catch_node);

            bytecode.at(
              start_try_block_instr_index
            ).jump_to = bytecode.size();

            bytecode.push_back(
              std::move(start_catch_block_instr)
            );

            ListType* catch_body_list = catch_node->body.get();

            for(auto start = catch_body_list->begin(); start != catch_body_list->end(); start++)  {
              generateByteCode(
                start->get(),
                true
              );
            }

            Instruction end_catch_block_instr = Instruction(
              InstructionOpCode::END_CATCH_BLOCK,
              bytecode.size()
            );

            bytecode.push_back(
              std::move(end_catch_block_instr)
            );


            bytecode.at(
              no_try_throw_jump_instr_index
            ).jump_to = bytecode.size();



            break;
          }

          // END: TRY/CATCH BLOCK


          // START: SHORT CIRCUT EVALUATION
          case NodeType::OP_LOGICAL_OR: {

            NodeLogicalOr* logical_or_node = node_cast<NodeLogicalOr*> (node);

            generateByteCode(
              logical_or_node->left.get(),
              false
            );


            bytecode.push_back(Instruction(
              InstructionOpCode::COPY,
              bytecode.size()
            ));

            bytecode.push_back(Instruction(
              InstructionOpCode::POP_JUMP_IF_TRUE,
              bytecode.size()
            ));


            // The reason why we cannot grab the instr pointer is due to the bytecode buffer reallocation and resulting in UB.
            // MUST USE the size_t instruction index
            size_t pop_jump_if_true_instr_index = bytecode.size() - 1; // Just pushed back


            // Pop off the (hanging) top value used for logical operation
            bytecode.push_back(
              Instruction(
                InstructionOpCode::Pop_Top,
                bytecode.size()
              )
            ); 

            generateByteCode(
              logical_or_node->right.get(),
              false
            );


            // std::cout << "pop_jump_if_false_instr_index: " << pop_jump_if_false_instr_index << std::endl;


            bytecode.at(pop_jump_if_true_instr_index).jump_to = bytecode.size();



            IF_DISCARD_EXPR;

            return ByteCodeEntry();

          }

          case NodeType::OP_LOGICAL_AND: {

            NodeLogicalAnd* logical_and_node = node_cast<NodeLogicalAnd*> (node);

            generateByteCode(
              logical_and_node->left.get(),
              false
            );


            bytecode.push_back(Instruction(
              InstructionOpCode::COPY,
              bytecode.size()
            ));

            bytecode.push_back(Instruction(
              InstructionOpCode::POP_JUMP_IF_FALSE,
              bytecode.size()
            ));


            // The reason why we cannot grab the instr pointer is due to the bytecode buffer reallocation and resulting in UB.
            // MUST USE the size_t instruction index
            size_t pop_jump_if_false_instr_index = bytecode.size() - 1; // Just pushed back


            bytecode.push_back(
              Instruction(
                InstructionOpCode::Pop_Top,
                bytecode.size()
              )
            ); 


            generateByteCode(
              logical_and_node->right.get(),
              false
            );


            // std::cout << "pop_jump_if_false_instr_index: " << pop_jump_if_false_instr_index << std::endl;

            bytecode.at(pop_jump_if_false_instr_index).jump_to = bytecode.size();



            IF_DISCARD_EXPR;

            return ByteCodeEntry();

          }
          // END: SHORT CIRCUT EVALUATION

          // START: OPERATORS
          case NodeType::OP_ADDITIVE: {

            NodeAdditive *node_additive = node_cast<NodeAdditive *>(node);

            // NOTE: MAKING SURE TO EVALUATE FROM LEFT TO RIGHT
            ByteCodeEntry left = generateByteCode(node_additive->left.get(), false);
            ByteCodeEntry right = generateByteCode(node_additive->right.get(), false);
            // NOTE: In case of left or right error handling or simliar - having it as RuntimeEntry


            size_t offset = bytecode.size();

            Instruction add_instr = Instruction(
                InstructionOpCode::Add,
                offset
            );

            add_instr.set_ast_node(node_additive);

            // TODO: emplace_back?
            bytecode.push_back(
              std::move(add_instr)
            );

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }
          case NodeType::OP_MULTIPLY: {

            NodeMultiply *node_multiply = node_cast<NodeMultiply *>(node);

            // NOTE: MAKING SURE TO EVALUATE FROM LEFT TO RIGHT
            ByteCodeEntry left = generateByteCode(node_multiply->left.get(), false);
            ByteCodeEntry right = generateByteCode(node_multiply->right.get(), false);
            // NOTE: In case of left or right error handling or simliar - having it as RuntimeEntry


            offset_type offset = bytecode.size();

            Instruction multiply_instr = Instruction(
                InstructionOpCode::Multiply,
                offset
            );

            multiply_instr.set_ast_node(node_multiply);

            // The "Reverse Polish Notation" Approach (extended with jumps for control flow) for the purposes of the stack machine execution
            bytecode.push_back(
              std::move(multiply_instr)
            );

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::OP_DIVIDE: {

            NodeDivide *node_divide = node_cast<NodeDivide *>(node);

            // NOTE: MAKING SURE TO EVALUATE FROM LEFT TO RIGHT
            ByteCodeEntry left = generateByteCode(node_divide->left.get(), false);
            ByteCodeEntry right = generateByteCode(node_divide->right.get(), false);
            // NOTE: In case of left or right error handling or simliar - having it as RuntimeEntry


            offset_type offset = bytecode.size();

            Instruction divide_instr = Instruction(
                InstructionOpCode::Divide,
                offset
            );

            divide_instr.set_ast_node(node_divide);

            bytecode.push_back(
              std::move(divide_instr)
            );

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::OP_SUBTRACT: {

            NodeSubtract* node_subtract = node_cast<NodeSubtract *>(node);

            // NOTE: MAKING SURE TO EVALUATE FROM LEFT TO RIGHT
            ByteCodeEntry left = generateByteCode(node_subtract->left.get(), false);
            ByteCodeEntry right = generateByteCode(node_subtract->right.get(), false);
            // NOTE: In case of left or right error handling or simliar - having it as RuntimeEntry


            size_t offset = bytecode.size();

            Instruction subtract_instr = Instruction(
                InstructionOpCode::Subtract,
                offset
            );

            subtract_instr.set_ast_node(node_subtract);

            // TODO: emplace_back?
            bytecode.push_back(
              std::move(subtract_instr)
            );

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::OP_EQUAL_TO: {
            NodeEqualTo* node_equal_to = node_cast<NodeEqualTo*>(node);

            ByteCodeEntry left = generateByteCode(node_equal_to->left.get(), false);
            ByteCodeEntry right = generateByteCode(node_equal_to->right.get(), false);

            offset_type offset = bytecode.size();

            Instruction instr = Instruction(
              InstructionOpCode::EqualsTo,
              offset
            );

            instr.set_ast_node(node_equal_to);

            bytecode.push_back(
              std::move(instr)
            );

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::OP_NOT_EQUAL_TO: {
            NodeNotEqualTo* node_not_equal_to = node_cast<NodeNotEqualTo*>(node);

            ByteCodeEntry left = generateByteCode(node_not_equal_to->left.get(), false);
            ByteCodeEntry right = generateByteCode(node_not_equal_to->right.get(), false);

            offset_type offset = bytecode.size();

            Instruction instr = Instruction(
              InstructionOpCode::NotEqualTo,
              offset
            );

            instr.set_ast_node(node_not_equal_to);

            bytecode.push_back(
              std::move(instr)
            );

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::OP_LESS_THAN: {
            NodeLessThan* node_less_than = node_cast<NodeLessThan*>(node);

            ByteCodeEntry left = generateByteCode(node_less_than->left.get(), false);
            ByteCodeEntry right = generateByteCode(node_less_than->right.get(), false);

            offset_type offset = bytecode.size();

            Instruction instr = Instruction(
              InstructionOpCode::LessThan,
              offset
            );

            instr.set_ast_node(node_less_than);

            bytecode.push_back(
              std::move(instr)
            );

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::OP_LESS_THAN_EQUAL_TO: {
            NodeLessThanEqualTo* node_less_than_eq_to = node_cast<NodeLessThanEqualTo*>(node);

            ByteCodeEntry left = generateByteCode(node_less_than_eq_to->left.get(), false);
            ByteCodeEntry right = generateByteCode(node_less_than_eq_to->right.get(), false);

            offset_type offset = bytecode.size();

            Instruction instr = Instruction(
              InstructionOpCode::LessThanEqualTo,
              offset
            );

            instr.set_ast_node(node_less_than_eq_to);

            bytecode.push_back(
              std::move(instr)
            );

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::OP_GREATER_THAN: {
            NodeGreaterThan* node_greater_than = node_cast<NodeGreaterThan*>(node);

            ByteCodeEntry left = generateByteCode(node_greater_than->left.get(), false);
            ByteCodeEntry right = generateByteCode(node_greater_than->right.get(), false);

            offset_type offset = bytecode.size();

            Instruction instr = Instruction(
              InstructionOpCode::GreaterThan,
              offset
            );

            instr.set_ast_node(node_greater_than);

            bytecode.push_back(
              std::move(instr)
            );

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::OP_GREATER_THAN_EQUAL_TO: {
            NodeGreaterThanEqualTo* node_greater_than_eq_to = node_cast<NodeGreaterThanEqualTo*>(node);

            ByteCodeEntry left = generateByteCode(node_greater_than_eq_to->left.get(), false);
            ByteCodeEntry right = generateByteCode(node_greater_than_eq_to->right.get(), false);

            offset_type offset = bytecode.size();

            Instruction instr = Instruction(
              InstructionOpCode::GreaterThanEqualTo,
              offset
            );

            instr.set_ast_node(node_greater_than_eq_to);

            bytecode.push_back(
              std::move(instr)
            );

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }


          // END: OPERATORS

          // START: Member/Attribute Access and Store

          case NodeType::MEMBER_ACCESS: {

            NodeGetMember* node_get_member = node_cast<NodeGetMember*>(node);

            generateByteCode(
              node_get_member->obj_or_expr.get(),
              false
            );

            assert(
              node_get_member->member_identifier.get()->node_type == NodeType::CONST_ID
            );

            NodeId* member_id_node = node_cast<NodeId*>(node_get_member->member_identifier.get());

            assert(
              member_id_node->symbol_ref != 0
            );

            Instruction member_id_instr = Instruction(
              InstructionOpCode::LOAD_MEMBER_ID,
              bytecode.size()
            );


            member_id_instr.set_ast_node(
              member_id_node
            );

            bytecode.push_back(
              std::move(member_id_instr)
            );

            Instruction get_member_instr = Instruction(
              InstructionOpCode::GET_MEMBER,
              bytecode.size()
            );

            get_member_instr.set_ast_node(node_get_member);


            bytecode.push_back(
              std::move(get_member_instr)
            );



            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::MEMBER_STORE: {

            NodeStoreMember* node_get_member = node_cast<NodeStoreMember*>(node);

            // Member store: object first, then right-hand side
            generateByteCode(
              node_get_member->obj_or_expr.get(),
              false
            );

            generateByteCode(
              node_get_member->expr_to_store.get(),
              false
            );



            assert(
              node_get_member->subscript_member_id.get()->node_type == NodeType::CONST_ID
            );

            NodeId* member_id_node = node_cast<NodeId*>(node_get_member->subscript_member_id.get());

            assert(
              member_id_node->symbol_ref != 0
            );

            Instruction subscript_member_id_to_store = Instruction(
              InstructionOpCode::STORE_MEMBER,
              bytecode.size()
            );


            subscript_member_id_to_store.set_ast_node(
              member_id_node
            );


            bytecode.push_back(
              std::move(subscript_member_id_to_store)
            );



            // Since it evalutes to the member stored - just like the assignment with assignment expressions
            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          // END: Member/Attribute Access and Store

          // START: Subscript Access and Store
          case NodeType::GET_SUBSCRIPT: {
           NodeGetSubscript* node_get_subscript = node_cast<NodeGetSubscript*>(node);

            generateByteCode(
              node_get_subscript->obj_or_expr.get(),
              false
            );


            ASTNode* subscript_expr = node_get_subscript->subscript_expr.get();

            generateByteCode(
              subscript_expr,
              false
            );


            Instruction subscript_expr_instr = Instruction(
              InstructionOpCode::GET_SUBSCRIPT,
              bytecode.size()
            );


            subscript_expr_instr.set_ast_node(
              node_get_subscript
            );


            bytecode.push_back(
              std::move(subscript_expr_instr)
            );


            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          // Right to Left
          case NodeType::STORE_SUBSCRIPT: {
           NodeStoreSubscript* node_store_subscript = node_cast<NodeStoreSubscript*>(node);

            generateByteCode(
              node_store_subscript->obj_or_expr.get(),
              false
            );

            ASTNode* subscript_expr = node_store_subscript->subscript_expr.get();

            generateByteCode(
              subscript_expr,
              false
            );

            // RHS (Right-Hand Side) is evaluated after the index
            generateByteCode(
              node_store_subscript->expr_to_store.get(),
              false
            );

            Instruction subscript_expr_instr = Instruction(
              InstructionOpCode::STORE_SUBSCRIPT,
              bytecode.size()
            );


            subscript_expr_instr.set_ast_node(
              node_store_subscript
            );


            bytecode.push_back(
              std::move(subscript_expr_instr)
            );


            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          // END: Subscript Access and Store

          // START: CONST VALUES AND LITERALS
          case NodeType::CONST_NUM: {
            NodeNum* node_num = node_cast<NodeNum*>(node);
            // num_type num_val = node_num->num_val;


            offset_type offset = bytecode.size();

            Instruction instr = Instruction(
                                  InstructionOpCode::LoadNumConst,
                                  offset);


            instr.set_ast_node(node_num);

            // TODO: emplace_back
            bytecode.push_back(std::move(instr));

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }
          case NodeType::CONST_ID: {
            NodeId* node_id = node_cast<NodeId *> (node);

            size_t offset = bytecode.size();

            Instruction instr;

            if(node_id->look_up_type == VarLookUpType::GLOBAL) {
              instr = Instruction(InstructionOpCode::LoadGlobalVar, offset);
            } else {
              instr = Instruction(InstructionOpCode::LoadVar, offset);
            }

            instr.set_ast_node(node_id);

            // TODO: emplace_back
            bytecode.push_back(std::move(instr));


            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::CONST_STRING: {
            NodeString* node_str = node_cast<NodeString*>(node);


            offset_type offset = bytecode.size();

            Instruction instr = Instruction(
                                  InstructionOpCode::LoadStrConst,
                                  offset);


            instr.set_ast_node(node_str);

            // TODO: emplace_back
            bytecode.push_back(std::move(instr));

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::TRUE: {
            NodeTrue* node_true = node_cast<NodeTrue*>(node);


            offset_type offset = bytecode.size();

            Instruction instr = Instruction(
                                  InstructionOpCode::LoadTrueConst,
                                  offset);


            instr.set_ast_node(node_true);

            // TODO: emplace_back
            bytecode.push_back(std::move(instr));

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::FALSE: {
            NodeFalse* node_false = node_cast<NodeFalse*>(node);


            offset_type offset = bytecode.size();

            Instruction instr = Instruction(
                                  InstructionOpCode::LoadFalseConst,
                                  offset);


            instr.set_ast_node(node_false);

            // TODO: emplace_back
            bytecode.push_back(std::move(instr));

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::DECL_NULL: {
            NodeNull* node_null = node_cast<NodeNull*>(node);


            offset_type offset = bytecode.size();

            Instruction instr = Instruction(
                                  InstructionOpCode::LoadNullConst,
                                  offset);


            instr.set_ast_node(node_null);

            // TODO: emplace_back
            bytecode.push_back(std::move(instr));

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          // END: CONST VALUES AND LITERALS



          // START: UNARY OPERATIONS
          case NodeType::OP_LOGICAL_NOT: {
            NodeLogicalNot* node_logical_not = node_cast<NodeLogicalNot*>(node);

            // Right to Left Evaluation
            generateByteCode(
              node_logical_not->expression.get(),
              false
            );


            offset_type offset = bytecode.size();

            Instruction instr = Instruction(
                                  InstructionOpCode::LogicalNot,
                                  offset);


            instr.set_ast_node(node_logical_not);


            // TODO: emplace_back
            bytecode.push_back(std::move(instr));

            IF_DISCARD_EXPR;

            return ByteCodeEntry();

          }



          // END: UNARY OPERATIONS

          case NodeType::DECL: {
            NodeDecl* node_decl = node_cast<NodeDecl*>(node);

            generateByteCode(
              node_decl->expression.get(),
              false
            );


            offset_type offset = bytecode.size();

            Instruction instr = Instruction(InstructionOpCode::Decl, offset);


            instr.set_ast_node(node_decl);

            bytecode.push_back(std::move(instr));

            // Discarding the value not needed here since the declaration pops off the top and is part of the runtime scope to be cleaned up (garbage-collected)

            return ByteCodeEntry();

          }
          case NodeType::OP_ASSIGNMENT: {
            // Assignment Expression is evaluted from right to left
            NodeAssignment* node_assignment = node_cast<NodeAssignment*>(node);

            generateByteCode(
              node_assignment->right.get(),
              false
            );

            assert(
              node_assignment->left.get()->node_type ==
              NodeType::CONST_ID
            );

            NodeId* node_id = node_cast<NodeId*>(node_assignment->left.get());

            offset_type offset = bytecode.size();

            Instruction instr;

            if(node_id->look_up_type == VarLookUpType::GLOBAL) {
              instr = Instruction(InstructionOpCode::GlobalAssign, offset);
            }
            else {
              instr = Instruction(InstructionOpCode::Assign, offset);
            }


            instr.set_ast_node(node_assignment);

            bytecode.push_back(std::move(instr));


            // In Decl, (a = 1) evaluates to 1 so that's why explicit discarding is needed
            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }
          case NodeType::SUM_ASSIGNMENT: {
            // Assignment Expression is evaluted from right to left
            NodeSumAssignment* node_assignment = node_cast<NodeSumAssignment*>(node);

            generateByteCode(
              node_assignment->right.get(),
              false
            );

            assert(
              node_assignment->left.get()->node_type ==
              NodeType::CONST_ID
            );

            NodeId* node_id = node_cast<NodeId*>(node_assignment->left.get());

            offset_type offset = bytecode.size();

            Instruction instr;

            if(node_id->look_up_type == VarLookUpType::GLOBAL) {
              instr = Instruction(InstructionOpCode::GlobalSumAssign, offset);
            }
            else {
              instr = Instruction(InstructionOpCode::SumAssign, offset);
            }


            instr.set_ast_node(node_assignment);

            bytecode.push_back(std::move(instr));


            // In Decl, (a = 1) evaluates to 1 so that's why explicit discarding is needed
            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }
          case NodeType::CALL_FUNC:{
            NodeFuncCall* node_func_call = node_cast<NodeFuncCall* >(node);

            generateByteCode(
              node_func_call->callee.get(),
              false
            ); // Load Function Name First

            // Then the evaluation of the function arguments

            ListType *list = node_cast<ListType *>(node_func_call->args.get());

            // Evaluate Function Arguments - left to right
            for(auto start = list->begin(); start != list->end(); start++) {
              generateByteCode(
                start->get(),
                false
              );
            }


            offset_type offset = bytecode.size();

            Instruction instr = Instruction(InstructionOpCode::Call, offset);

            instr.set_ast_node(node_func_call);

            // TODO: emplace_back
            bytecode.push_back(std::move(instr));


            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::EXPRESSION_COMMA: {
            NodeExpressionComma* node_expr_comma = node_cast<NodeExpressionComma*>(node);

            ListType *list = node_cast<ListType *>(node_expr_comma->body.get());

            generateByteCode(
              list->at(0).get(),
              true
            );

            generateByteCode(
              list->at(1).get(),
              false
            );

            IF_DISCARD_EXPR;

            return ByteCodeEntry();

          }

          case NodeType::TERNARY_CONDITIONAL: {
            NodeTernary* node_ternary = node_cast<NodeTernary*>(node);

            generateByteCode(
              node_ternary->condition.get(),
              false
            );

            bytecode.push_back(Instruction(
              InstructionOpCode::TERNARY_JUMP_IF_FALSE,
              bytecode.size()
            ));

            // The reason why we cannot grab the instr pointer is due to the bytecode buffer reallocation and resulting in UB.
            // MUST USE the size_t instruction index
            size_t ternary_jump_if_false_instr_index = bytecode.size() - 1; // Just pushed back

            generateByteCode(
              node_ternary->left.get(),
              false
            );

            bytecode.push_back(Instruction(
              InstructionOpCode::JUMP,
              bytecode.size()
            ));

            size_t jump_to_the_end_of_ternary = bytecode.size() - 1; // Just pushed back

            // Jump to the beginning of the "right" expression of the ternary
            bytecode.at(
              ternary_jump_if_false_instr_index
            ).jump_to = bytecode.size();

            generateByteCode(
              node_ternary->right.get(),
              false
            );



            bytecode.at(
              jump_to_the_end_of_ternary
            ).jump_to = bytecode.size();


            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::LAMBDA: {

            assert(context != nullptr);

            NodeLambdaExpression* node_lambda = node_cast<NodeLambdaExpression* >(node);

            std::string lambda_name = generate_lambda_name();

            node_lambda->name = lambda_name;
            node_lambda->symbol_ref = context->insert_if_not_and_get_symbol_offset(lambda_name);

            // RESUME 0
            ByteCodeBuffer section_bytecode = ByteCodeBuffer();

            section_bytecode.push_back(
              Instruction(
                InstructionOpCode::Resume,
                section_bytecode.size()
              )
            );
            // RESUME 0

            ByteCodeSection bytecodesection = ByteCodeSection(
              lambda_name,
              std::move(section_bytecode),
              ByteCodeSectionType::LAMBDA
            );

            bytecodesection.set_ast_node(node_lambda);

            program_segment[lambda_name] = std::move(bytecodesection);


            // START: LOAD CAPTURES | VARIABLE CAPTURES

            ListType* captured = node_lambda->captured.get();
            for(auto start = captured->begin(); start != captured->end(); start++) {

              assert(
                start->get()->node_type == NodeType::CONST_ID
              );

              NodeId* node_id = node_cast<NodeId *> (start->get());

              // Never captures a global variable
              assert(
                node_id->look_up_type == VarLookUpType::LOCAL
              );

              size_t offset = bytecode.size();

              Instruction instr = Instruction(InstructionOpCode::CaptureVar, offset);

              instr.set_ast_node(node_id);

              bytecode.push_back(std::move(instr));

            }

            // END: LOAD CAPTURES | VARIABLE CAPTURES

            Instruction make_lambda_instr = Instruction(
              InstructionOpCode::MAKE_LAMBDA,
              bytecode.size()
            );

            make_lambda_instr.set_ast_node(node_lambda);

            bytecode.push_back(
              std::move(make_lambda_instr)
            );


            // Save the previous segment as a tmp so that we can reset it back to the current section of the bytecode generation.
            // This solution is built as to to work recursively so that we can implement lambdas :)
            std::string previous_segment = current_program_segment;

            current_program_segment = lambda_name;

            ListType* body = node_cast<ListType*>(node_lambda->body.get());


            for(auto start = body->begin(); start != body->end(); start++) {
              generateByteCode(start->get(), true);
            }

            current_program_segment = previous_segment; // Reset to the previous segment


            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::HashTableExpr: {
            NodeHashTableExpression* node_expr = node_cast<NodeHashTableExpression* >(node);

            ListType* keys_list = node_expr->keys.get();
            ListType* values_list = node_expr->values.get();


            assert(
              keys_list->size() == values_list->size()
            );

            for(size_t i = 0; i < keys_list->size(); i++) {

              generateByteCode(
                keys_list->at(i).get(),
                false
              );

              generateByteCode(
                values_list->at(i).get(),
                false
              );

            }

            Instruction instr = Instruction(
                InstructionOpCode::MAKE_HASH_TABLE_EXPR,
                bytecode.size()
            );

            instr.set_ast_node(node_expr);

            bytecode.push_back(
              std::move(instr)
            );


            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          case NodeType::ArrayExpr: {
            NodeArrayExpression* node_expr = node_cast<NodeArrayExpression* >(node);

            ListType* values_list = node_expr->values.get();


            for(size_t i = 0; i < values_list->size(); i++) {

              generateByteCode(
                values_list->at(i).get(),
                false
              );

            }

            Instruction instr = Instruction(
                InstructionOpCode::MAKE_ARRAY_EXPR,
                bytecode.size()
            );

            instr.set_ast_node(node_expr);

            bytecode.push_back(
              std::move(instr)
            );


            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }

          default: {
            assert(
              "Invalid Instruction" && 0
            );
          }
        }

        return ByteCodeEntry();

      }


  };

} // namespace ByteCodeGenerator

#endif