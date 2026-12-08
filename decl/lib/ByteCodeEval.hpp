
#ifndef HEADER_DECL_BYTE_CODE_EVAL // OR #pragma once

#define HEADER_DECL_BYTE_CODE_EVAL

#include <iostream>
#include <string>
#include <vector>

#include <cassert>

#define DECL_COMPILER_VERBOSE

#define DECL_LOG_INFO

#include <decl/lib/Utility.hpp>

#include <decl/lib/AstParser.hpp>

#include <decl/lib/DeclAPI.hpp>

#include <decl/lib/ByteCodeGenerator.hpp>


using namespace AstParser;

using namespace ByteCodeGenerator;

using namespace DeclAPI;


namespace ByteCodeEval {
  inline Value plus(const LexAnalysis::Token& token, const Value& left, const Value& right) {

      /*
        switch(t) {
          ...
          case ValueType::Number: {
            // THE SINGLE IF STATEMENT IS MORE EFFICIENT THAN THE SWITCH CASE IF WE DON'T NEED THE WHOLE SWITCH CASE. THIS IS BECAUSE THE SWITCH CASE IS "CONDITIONAL JMP + INDIRECT JMP" WHERE THE IF IS JUST A "CONDITIONAL JMP". PLUS, IT IS MUCH MORE EASIER TO MAINTAIN SINCE THERE IS NO NESTED SWITCH CASE.
            // WE CAN DO THIS SINCE THE RIGHT VALUE IS REQUIRED TO BE OF THE TYPE OF THE LEFT VALUE IN DECL WHEN USING BUILT-IN OPERATORS SUCH AS PLUS, MINUS, MULTIPICATION, ETC. IN OTHER WORDS, WE CAN'T DO THE FOLLOWING IN DECL: 12 + "100".
            // THIS HAS BECOME A SPECIFICATION FOR THE PURPOSES OF CONSISTENCY OF THE LANGUAGE ITSELF AND PERFORMANCE.
            if(right.type != ValueType::Number) {
            }
          }
          default: {
            break;
          }
        }
      */
      ValueType t = left.type;

      switch(t) {
          case ValueType::Boolean: {
              break;
          }
          case ValueType::Null: {
              break;
          }
          case ValueType::Number: {
              if(right.type != ValueType::Number) {
                  throw RuntimeException(
                    "Right operand not a number at " + std::to_string(token.get_line()) // TODO: PUT TOGETHER A BETTER ERROR MESSAGE
                  );
              }

              return left.num.plus(right.num);
          }
          case ValueType::String: {
              break;
          }
          case ValueType::Array: {
              break;
          }
          case ValueType::HashTable: {
              break;
          }
          default: {
              break;
              // _BRANCH_UNREACHABLE();
          }

      }

      // TODO: throw mayble?
      return Null();

  }

  inline Value multiply(const LexAnalysis::Token& token, const Value& left, const Value& right) {

      ValueType t = left.type;

      switch(t) {
          case ValueType::Boolean: {
              break;
          }
          case ValueType::Null: {
              break;
          }
          case ValueType::Number: {
              if(right.type != ValueType::Number) {
                  throw RuntimeException(
                    "Right operand not a number at " + std::to_string(token.get_line()) // TODO: PUT TOGETHER A BETTER ERROR MESSAGE
                  );
              }

              return left.num.multiply(right.num);
          }
          case ValueType::String: {
              break;
          }
          case ValueType::Array: {
              break;
          }
          case ValueType::HashTable: {
              break;
          }
          default: {
              break;
              // _BRANCH_UNREACHABLE();
          }

      }

      // TODO: throw mayble?
      return Null();

  }
}

namespace ByteCodeEval {

  // THE ENUM THAT USED TO IDENTIFY A SCOPE FROM THE std::vector<RuntimeScopeFrame> runtime_scope_stack
  enum class RuntimeScopeWhence {
    TOP_LEVEL, // Global variables, functions, and built-in vars, namespaces and functions
    IF,
    WHILE,
    FUNCTION,
  };

  // Scope_table is used for definitions/declarations of variables and function definitions
  // YIKES: Decl keyword is a bit ambigious since you are both declaring and definiting a variable ...
  using scope_table = hash_map<size_t, Value>;

  class RuntimeScopeFrame {
    public:
      RuntimeScopeWhence scope_whence;
      scope_table scope;

      RuntimeScopeFrame() {}

      RuntimeScopeFrame(RuntimeScopeWhence whence) : scope_whence{whence} {}

      // NO IS_DEFINED LOOKUP FUNCTION OR SIMILAR SINCE THIS WAY, WE ARE AVODING THE POTENTIAL DOUBLE-LOOK SO I JUST CHECK IF THE ENTRY IS OUT OF REACH WHEREEVER I NEED TO PERFORM THE LOOKUP
      scope_table::iterator out_of_reach() {
        return scope.end();
      }

      // MAYBE TODO: insert_def_entry(size_t, Value&&)


      void insert_def_entry(size_t sym, const Value& value) {
        // TODO: Is scope.insert more efficient?
        scope[sym] = value;
      }

      scope_table::iterator find(size_t symbol_ref) {
        return scope.find(symbol_ref);
      }

  };

  // TODO: Look for something faster than std::vector for a stack - maybe std::stack?
  using StackContainer = std::vector<Value>;

  struct StackMachine {
    StackContainer stack;


    /*
    StackMachine() = default;

    StackMachine(StackMachine&& other) noexcept :  stack{std::move(other.stack)} {

    }
    StackMachine&operator=(StackMachine&& other) {
        stack = std::move(other.stack);

        return *this;
    }
    */

    void push(Value&& val) {
        stack.push_back(std::move(val));
    }

    void push(const Value& val) {
        stack.push_back(val);
    }

    Value pop_and_ret() {

        assert(stack.size() != 0); // For unit testing

        Value v = std::move(stack.back()); // Move it first since the pop invokes the destructor

        stack.pop_back();

        return v;
    }

    size_t size() {
        return stack.size();
    }

  };

  // C++ (Implicit Move Generation) - supported since C++11: Check the assembly for it.
  // Implicit Move Generation is applied for all members that are specialized containers considering they are "moveable" as well
  // Inspired by the naming of stack/call frame
  struct VMFrame {
    StackMachine stack_machine;
    RuntimeScopeFrame runtime_scope_frame;

    ByteCodeSection* byte_code_section {nullptr};
    ByteCodePtr current_bytecode_pos {nullptr}; // Keeping track of where the execution of a section left off via pointer increment

    VMFrame() = default;

    ByteCodePtr get_end_of_bytecode() {
        return byte_code_section->get_end_of_bytecode();
    }

    /*
    VMFrame(VMFrame&& other) noexcept {
        std::cout << "VMFrame(VMFrame&&)" << std::endl;
        stack_machine = std::move(other.stack_machine);
        runtime_scope_frame = std::move(other.runtime_scope_frame);
        byte_code_section = other.byte_code_section;
        current_bytecode_pos = other.current_bytecode_pos;
    }
    */

  };

  using VMStack = std::vector<VMFrame>;

  class ByteCodeVM {
    public:

    VMStack vm_stack;
    Value last_main_value; // NOTE FOR UNIT TESTING PURPOSES

    ByteCodeVM() = default;

    void set_main_section(ByteCodeSection* main_section) {
        // vm_stack.reserve(100); // See the CAUTION below

        VMFrame vmframe;

        vmframe.byte_code_section = main_section;
        vmframe.current_bytecode_pos = main_section->get_start_of_bytecode();

        vm_stack.push_back(
            std::move(vmframe)
        );
    }

    void define_function_section(ByteCodeSection* func_section) {
        assert(
            vm_stack.size() == 1 // Main program MUST BE SET UP since this is where the function definitions and built-in definitions reside
        );

        RuntimeScopeFrame& runtime_scope = vm_stack.back().runtime_scope_frame;

        assert(
            func_section->type == ByteCodeSectionType::FUNC &&
            func_section->ast_node != nullptr
        ); // Ensure it is a Function Section

        NodeFunction* node_func = node_cast<NodeFunction* >(func_section->ast_node);

        runtime_scope.insert_def_entry(
            node_func->symbol_ref,
            Value(func_section)
        );


    }

    void clear_main_program() {
        // Main section of the program is always present at vm_stack.at(0)
        assert(
            vm_stack.size() == 1
        );

        // This clears and garbage-collects the main program scope/section
        vm_stack.pop_back();
    }

    void clear_current_section() {
        // This clears and garbage-collects the current section
        // Primarily used when clearning up the function section
        vm_stack.pop_back();
    }


    void execute() {

        while(true) {
            _CALL: {}

            // CAUTION: Upon the vm_stack reallocation, these pointer addresses are moved and WILL RESULT IN SEGMATION DUMPED unless treated carefully
            // MAKE SURE TO ALWAYS JUMP TO _CALL AFTER ANY MUTATION OF vm_stack such as push_back and similar.
            VMFrame* current_vmframe = &vm_stack.back();
            StackMachine* stack_machine = &current_vmframe->stack_machine;

            // std::cout << "_CALL" << std::endl;
            while(
                current_vmframe->current_bytecode_pos 
                        != current_vmframe->get_end_of_bytecode()
            ) {

                // std::cout << current_vmframe->byte_code_section->section_name << std::endl;
                // std::cout << "stack_machine.size(): " << stack_machine->size() << std::endl;
                // std::cout << stack_machine << std::endl;
                // std::cout << current_vmframe->current_bytecode_pos->to_string_readable() << std::endl;

                ByteCodePtr bytecode_instruction = current_vmframe->current_bytecode_pos;

                InstructionOpCode instr_op_code = bytecode_instruction->code;

                switch(instr_op_code) {
                   case InstructionOpCode::Call: {

                    NodeFuncCall* node_func_call = node_cast<NodeFuncCall* >(
                        bytecode_instruction->ast_node);

                    ListType *args_list = node_cast<ListType *>(node_func_call->args.get());

                    std::vector<Value> args;

                    args.reserve(args_list->size());
                    args.resize(args_list->size()); // Effecting the args.size()

                    // Store the arguments in the left-to-right representation - traversing them
                    for(size_t i = args_list->size(); i > 0; i--) {
                        args[i-1] = stack_machine->pop_and_ret();
                    }

                    // Pop the function callee
                    Value callee = stack_machine->pop_and_ret();

                    if(callee.type == ValueType::ByteCodeSectionFunc) {
                        ByteCodeSection* func_section = callee.func_section;

                        NodeFunction* node_func = node_cast<NodeFunction*>(
                            func_section->ast_node
                        );

                        ListType *params_list = node_cast<ListType *>(
                            node_func->params.get()
                        );

                        // Making sure that the number of arguments provided match with the callee
                        assert(
                            args.size() == params_list->size()
                        );

                        auto args_start = args.begin();

                        // Building up the scope for the function called so that the function can look up its local variable
                        // e.g. func func1(arg1, arg2)

                        RuntimeScopeFrame runtime_scope_frame = RuntimeScopeFrame(RuntimeScopeWhence::FUNCTION);

                        for(auto start = params_list->begin(); start != params_list->end(); start++) {
                            NodeId* node_id = node_cast<NodeId*>(start->get());

                            assert(node_id->symbol_ref != 0);

                            // TODO: At some point, we must address the performance issue of "args + scope" double copying - vector insert + hash table insert
                            runtime_scope_frame.insert_def_entry(
                                node_id->symbol_ref,
                                *args_start // Evaluated Argument
                            );

                            args_start++;

                        }


                        // Building the vmframe for the function CALL execution
                        VMFrame vmframe;

                        vmframe.byte_code_section = func_section;
                        vmframe.current_bytecode_pos = func_section->get_start_of_bytecode();
                        vmframe.runtime_scope_frame = std::move(runtime_scope_frame);

                        // vmframe.stack_machine = StackMachine();
                        // vmframe.stack_machine.stack = StackContainer();

                        current_vmframe->current_bytecode_pos++; // Advance CALL before any mutation of the vm_stack since it triggers the reallocation

                        vm_stack.push_back(
                            std::move(vmframe)
                        );

                        // PROVES THE CAUTION ABOVE
                        // stack_machine = &vm_stack.at(0).stack_machine;

                        goto _CALL;

                    }


                    break;
                   }
                   case InstructionOpCode::LoadConst: {
                        NodeNum* node_num = node_cast<NodeNum*>(
                            bytecode_instruction->ast_node
                        );

                        Value value_num = makeNumber(
                            node_num->num_val
                        );

                        stack_machine->push(
                            std::move(value_num)
                        );

                        break;
                    }

                    case InstructionOpCode::LoadVar: {
                        NodeId* node_id = node_cast<NodeId *> (
                            bytecode_instruction->ast_node
                        );

                        /*
                        {
                            let a;
                            {
                                // Look up one level up in reverse
                                {
                                    a; // Look up one level up in reverse
                                }
                            }
                        }
                        */

                        bool var_found = false;
                        // TODO: WRITE THIS LOOP AS POINTER INCREMENT AND DECREMENT FOR BETTER/EXTRA PERFORMANCE - CONFIRM THAT THIS IS THE CASE FOR RBEGIN() SO THAT THERE IS A PERFORMANCE IMPROVEMENT
                        // See: https://en.cppreference.com/cpp/container/vector/rbegin
                        for(size_t i = vm_stack.size(); i > 0; i--) {
                            RuntimeScopeFrame& runtime_scope = vm_stack[i - 1].runtime_scope_frame;
                            scope_table::iterator def_entry = runtime_scope.find(node_id->symbol_ref);

                            // The first variable found wins.
                            if(def_entry != runtime_scope.out_of_reach()) {

                                var_found = true;

                                stack_machine->push(
                                    def_entry->second
                                );
                                break;
                            }
                        }

                        // NOTE: Throwing "NOT DEFINED" at runtime. However, we are looking to move the variable lookup to happen during the static compilation stage (at compile-time).
                        if(!var_found) {
                            // TODO: Use node_id to construct this message
                            std::string message = "Variable Not defined at " + node_id->token.get_loc();
                            std::cout << message << std::endl;
                            throw RuntimeException(
                                std::move(message)
                            );
                        }


                        break;
                    }

                    // START: OPERATIONS
                    case InstructionOpCode::Add: {
                        // Since the stack machnine pushes and pop, we are rearranging the order of what is left and what is right in the bytecode execution.
                        // This may not be necessary but it is a good practice since sometimes we are evaluating from left to right and at other times, from right to left. The bytecode arranges this evaluation operator precedence anyway but, however, this is for code maintaince and better understanding of what we are doing in code.
                        Value right = stack_machine->pop_and_ret();
                        Value left = stack_machine->pop_and_ret();

                        ASTNode* ast_node = bytecode_instruction->ast_node;

                        stack_machine->push(
                            plus(
                                ast_node->token,
                                left,
                                right
                            )
                        );




                        break;
                    }
                    case InstructionOpCode::Multiply: {
                        Value right = stack_machine->pop_and_ret();
                        Value left = stack_machine->pop_and_ret();

                        ASTNode* ast_node = bytecode_instruction->ast_node;

                        stack_machine->push(
                            multiply(
                                ast_node->token,
                                left,
                                right
                            )
                        );

                        break;
                    }
                    // END: OPERATIONS

                    case InstructionOpCode::Pop_Top: {
                        // FOR UNIT TESTING PURPOSES
                        assert(stack_machine->size() != 0);

                        Value val = stack_machine->pop_and_ret();

                        // FOR UNIT TESTING PURPOSES
                        if(
                            current_vmframe->byte_code_section->type == ByteCodeSectionType::MAIN &&
                            current_vmframe->current_bytecode_pos+1 == current_vmframe->get_end_of_bytecode()
                        ) {
                            last_main_value = val;
                        }

                        break;
                    }

                    case InstructionOpCode::Return: {
                        Value val = stack_machine->pop_and_ret(); // The Reference Counter Implementation ensure that the "return" value stays alive after we clean up the the callee vm_stack frame.

                        // Pop off and destroy the Callee VMFrame
                        clear_current_section();

                        // For unit testing and debugging purposes
                        // TODO: Add a macro flag for this
                        assert(
                            vm_stack.size() != 0
                        );

                        // Push the value to the caller stack machine
                        vm_stack.back().stack_machine.push(
                            std::move(val)
                        );

                        goto _CALL;
                    }
                    default: {
                        std::cout << "Invalid Instruction" << std::endl;
                        break;
                    }
                }

                // Advance
                // NOTE: NOT ADVANCING BY OFFSET FOR THE TIME BEING
                current_vmframe->current_bytecode_pos++;


            }


            break;
        }

    }


  };


}



#endif