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

#include <decl/lib/DeclAPI.hpp>

using namespace DeclAPI;
using namespace AstParser;

namespace ByteCodeGenerator {

  enum class InstructionOpCode {
    LoadVar,
    LoadConst,

    // Operants
    Add,
    Multiply,


    NO_OP,

    Pop_Top,

    Invalid,
  };


  const char* opCodeToReadable(InstructionOpCode op_code) {
    switch(op_code) {
      case InstructionOpCode::LoadVar: {
        return "LoadVar";
      }
      case InstructionOpCode::LoadConst: {
        return "LoadConst";
      }

      case InstructionOpCode::Add: {
        return "Add";
      }

      case InstructionOpCode::Multiply: {
        return "Multiply";
      }

      case InstructionOpCode::Pop_Top: {
        return "Pop_Top";
      }

      default: {
        return nullptr;
      }
    };
  }


  // TODO: WHAT TYPE SHOULD THE BYTE OFFSET BE?
  using offset_type = size_t;

  struct Instruction {

    union {
      Instruction* jump_to;
      Instruction* call_to;
    };

    offset_type offset {0};
    /*
    Value val; // TODO: Value Maybe? if absolutely indispensable.
    */
    // NOTE: Prefer ASTNode as it already consists of all the (const) literal values needed - parsed and acquired at compile time. E.g. CONST_NUM, CONST_ID, etc.
    ASTNode* ast_node {nullptr};

    InstructionOpCode code {InstructionOpCode::Invalid};


    Instruction(InstructionOpCode&& code, offset_type offset) : code {code}, offset{offset} {}


    void set_ast_node(ASTNode* ast_to_set) {
      ast_node = ast_to_set;
    }

    std::string to_string_readable(NodeParser* node_parser) {
      const size_t max_width = 40; // Note: It must be an even number
      std::string offset_string = std::to_string(offset);


      // For a dynamic formatting, we need to know the maximum offset of a byte array - the same goes for the op_code but we already know the maximum length of a readable opCode given the opCodeToReadable function above.
      std::string left_padding = repeat_string(
        " ",
        (max_width/2) - offset_string.size()
      );

      std::string op_code = opCodeToReadable(code);

      std::string center_padding = repeat_string(
        " ",
        (max_width/2) - op_code.size() //  + val.size()
      );

      return left_padding + std::to_string(offset) + " " + op_code + center_padding + node_parser->node_ptr_to_string(ast_node);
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

  };

  /*
  // Assigned to Names (Lvalue-like targets): When you assign an expression to a variable (x = a + b), an instruction like STORE_FAST or STORE_NAME pops the top pointer off the stack and binds it to the variable's slot or namespace dictionary.
  // Explicitly Discarded (POP_TOP): If an expression is evaluated solely for its side effects (like calling print("hi") or writing a standalone a + b statement without assigning it), the compiler emits a POP_TOP instruction. This pops the unused return pointer off the stack and decrements its reference count so it can be garbage-collected.
  */

  // Used for expressions, const (vars), and literals
  #define IF_DISCARD_EXPR  if(discard_expr) { \
              bytecode.push_back(             \
                Instruction(                  \
                  InstructionOpCode::Pop_Top, \
                  current_offset              \
                )                             \
              );                              \
            }                                 \

  class Generator {
    public:
      std::vector<Instruction> bytecode;
      Context* context { nullptr };
      size_t current_offset {0};

      Generator() = default;

      Instruction* getByteCode() {
        return bytecode.data() + 0;
      }

      Instruction* getEndOfByteCode() {
        return bytecode.data() + bytecode.size();
      }

      // evaluateProgramNode means that we are evaluting the entire program - not a single expression or similar
      ByteCodeEntry generateProgram(const SmartASTNode& node) {
        return generateByteCode(node.get());
      }

      ByteCodeEntry generateByteCode(ASTNode* node, bool discard_expr = true) {

        NodeType t = node->node_type;

        switch(t) {

          case NodeType::BLOCK: {
            NodeBlock* node_block = node_cast<NodeBlock*>(node);

            size_t block_size = node_block->block_size();

            if(block_size == 0) {
              return ByteCodeEntry();
            }

            for(size_t i = 0; i < block_size - 1; i++) {

            }

            // NOTE: INSTEAD OF DOING:
            // Value result;
            // for (...)  {
            //  result = eval(...)
            // }
            // return result;
            // DO THE FOLLOWING (with block_size-1) AS THE ABOVE IS THE UNNECESARY MOVE ASSIGNMENT

            ByteCodeEntry result = generateByteCode(
              node_block->at(block_size - 1).get()
            );

            return result;

          }
          // START: OPERATORS
          case NodeType::OP_ADDITIVE: {

            NodeAdditive *node_additive = node_cast<NodeAdditive *>(node);

            // NOTE: MAKING SURE TO EVALUATE FROM LEFT TO RIGHT
            ByteCodeEntry left = generateByteCode(node_additive->left.get(), false);
            ByteCodeEntry right = generateByteCode(node_additive->right.get(), false);
            // NOTE: In case of left or right error handling or simliar - having it as RuntimeEntry

            current_offset += 2;

            // TODO: Emplace?
            bytecode.push_back(
              Instruction(
                InstructionOpCode::Add,
                current_offset
              )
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

            current_offset += 2;

            bytecode.push_back(
              Instruction(
                InstructionOpCode::Multiply,
                current_offset
              )
            );

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }
          // END: OPERATORS
          case NodeType::CONST_NUM: {
            NodeNum* node_num = node_cast<NodeNum*>(node);
            // num_type num_val = node_num->num_val;

            current_offset += 2;

            Instruction instr = Instruction(InstructionOpCode::LoadConst, current_offset);


            instr.set_ast_node(node_num);

            /*
            instr.set_val(
              makeNumber(num_val)
            );
            */

            // TODO: emplace_back
            bytecode.push_back(std::move(instr));

            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }
          case NodeType::CONST_ID: {
            NodeId* node_id = node_cast<NodeId *> (node);

            current_offset += 2;


            Instruction instr = Instruction(InstructionOpCode::LoadVar, current_offset);

            /*
            instr.set_val(
              node_id->token.get_val()
            );
            */

            instr.set_ast_node(node_id);

            // TODO: emplace_back
            bytecode.push_back(std::move(instr));


            IF_DISCARD_EXPR;

            return ByteCodeEntry();
          }
          default: {
            break;
          }
        }

        return ByteCodeEntry();

      }


  };

} // namespace ByteCodeGenerator

#endif