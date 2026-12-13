
#ifndef HEADER_DECL_AST_VIRTUAL_MACHINE // OR #pragma once

#define HEADER_DECL_AST_VIRTUAL_MACHINE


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

namespace AstVirtualMachine {
  inline Value plus(const LexAnalysis::Token&, const Value&, const Value&) function_always_inline;

  // Moving all the necessary DECL Operations Function for the AstVirtualMachine alone - as it is separate from the S2S Usage.
  // In this case, we need to pass around the token instead of builing the error message at the time of the DeclAPI operation - which would be really slow and the error message is supposed to be built at the time of throwing the exception determined by the if statement: The "Built it only when you NEED TO THROW IT" approach
  // TODO: For this reason, I need to introduce the DeclAPI::S2S namespace
  // THERE ARE NO EXPLITIC C++ UNIT TESTS FOR THIS. HOWEVER, WE UNIT TEST EVERYTHING THROUGH /tests/astruntime/main.cpp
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

    inline Value getMember(const LexAnalysis::Token& token, const Value& value, size_t member_offset) {

        ValueType t = value.type;

        switch(t) {
            case ValueType::String: {
                ObjString* obj_str = obj_cast<ObjString*>(value.obj.get_ptr());

                MemberFunctions::offset_table& string_members = obj_str->context->member_functions.string_members;

                MemberFunctions::offset_table::iterator entry = string_members.find(member_offset);

                if(entry != string_members.end()) {
                    return FunctionBind(value.obj, entry->second);
                }

                // TODO: THROW message?
                // return FunctionBind();
                return Null();

            }
            case ValueType::Array: {
                ObjArray* obj_arr = obj_cast<ObjArray*>(value.obj.get_ptr());

                MemberFunctions::offset_table& array_members = obj_arr->context->member_functions.array_members;

                MemberFunctions::offset_table::iterator entry = array_members.find(member_offset);

                if(entry != array_members.end()) {
                    return FunctionBind(value.obj, entry->second);
                }

                // TODO: THROW message?
                // return FunctionBind();
                return Null();

            }
            case ValueType::HashTable: {
                break;
            }
            case ValueType::Namespace: {
                ObjNamespace* _namespace = obj_cast<ObjNamespace*>(value.obj.get_ptr());
                namespace_look_up_table& namespace_table = _namespace->namespace_table;

                namespace_look_up_table::iterator entry = namespace_table.find(member_offset);

                if(entry != namespace_table.end()) {
                    // COPY CONSTRUCTOR INVOKED HERE
                    return entry->second;
                }

                return Null();
            }
            default: {
                // TODO: THROW message
                break;
            }
        }

        return Null();

    }

}

namespace AstRuntime {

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

}


namespace AstVirtualMachine {
  using namespace AstRuntime;


  // TODO: HERE SET UP ALL THE BUILT-IN symbols, functions such as stdout, etc. NOTE WE GET ALL OF THE BUILT-IN STUFF FROM THE CONTEXT AND REINSERTED IT HERE

  // THE ENUM THAT THE EVAL RETURNS
  enum class RuntimeEntryWhence {
    TOP_LEVEL,
    RETURN,
    BREAK,
    CONTINUE,
    IGNORED, // NOTE: USED WHEN THE WHENCE DOESN'T MATTER
  };

  class RuntimeEntry {
    public:
      RuntimeEntryWhence whence;
      Value val;

      RuntimeEntry() {

      }

      RuntimeEntry(RuntimeEntryWhence whence, Value&& val) noexcept : whence{whence}, val{std::move(val)} {}

      RuntimeEntry(RuntimeEntryWhence whence, const Value& val) : whence{whence}, val{val} {}

      RuntimeEntry(const RuntimeEntry& other) : whence{other.whence}, val{other.val} {}

      RuntimeEntry(RuntimeEntry&& other) noexcept : whence{other.whence}, val{std::move(other.val)} {}


      RuntimeEntry& operator=(const RuntimeEntry& other) {
        whence = other.whence;
        val = other.val;
        return *this;
      }

      RuntimeEntry& operator=(RuntimeEntry&& other) {
        whence = other.whence; // NOTE: PRIMITIVE SO NO STD::MOVE OR SWAPPING IT IN ANY WAY
        val = std::move(other.val);
        return *this;
      }
  };

  class AstEvaluator {
    public:
      std::vector<RuntimeScopeFrame> runtime_scope_stack;
      Context* context { nullptr };

      AstEvaluator() {

      }

      void attach_context(Context* context) {
        this->context = context;
      }

      void push_runtime_scope(RuntimeScopeFrame&& runtime_scope_frame) {
        runtime_scope_stack.push_back(std::move(runtime_scope_frame));
      }

      void pop_runtime_scope() {
        runtime_scope_stack.pop_back();
      }

      RuntimeScopeFrame& last() {
        assert(runtime_scope_stack.size() != 0);

        return runtime_scope_stack[
          runtime_scope_stack.size() - 1
        ];
      }

      void setUpBuilts(RuntimeScopeFrame& runtime_scope_frame) {
        Context::BuiltIns& builtsin = context->builtins;

        for(auto start = builtsin.scope.begin(); start != builtsin.scope.end(); start++) {
          size_t key_sym = start->first;
          const Value& value = start->second;
          runtime_scope_frame.insert_def_entry(key_sym, value);
        }

      }


      // evaluateProgramNode means that we are evaluting the entire program - not a single expression or similar
      RuntimeEntry evaluateProgramNode(const SmartASTNode& node) {
        RuntimeScopeFrame runtime_scope_frame = RuntimeScopeFrame(RuntimeScopeWhence::TOP_LEVEL);

        setUpBuilts(runtime_scope_frame); // NOTE: USING A FUNCTION IN CASE WE WANT TO ISOLATE setUpBuilts and set them up somewhere else in the code

        push_runtime_scope(std::move(runtime_scope_frame));

        RuntimeEntry runtime_entry = evaluateNode(node.get());

        pop_runtime_scope();

        return runtime_entry;

      }

      RuntimeEntry evaluateNode(ASTNode* node) {

        NodeType t = node->node_type;

        switch(t) { // TODO: Rearrange the switch case so that the values are densely packed for the proper jump table

          case NodeType::DECL: {
            NodeDecl *node_decl = node_cast<NodeDecl *>(node);

            // Score it in the scope - last in order
            RuntimeScopeFrame& last = runtime_scope_stack.back();

            const Value& decl_expr = evaluateNode(node_decl->expression.get()).val;

            last.insert_def_entry(
              node_decl->symbol_ref,
              decl_expr // TODO: Move
            );


            break;
          }
          case NodeType::FUNCTION: {
            NodeFunction* node_func = node_cast<NodeFunction *>(node);
            Value func_v = context->makeObjAstRuntimeFuncDef(node_func);


            // Score it in the scope - last in order
            // Conversely, func can only be defined at the top level anyway
            RuntimeScopeFrame& last = runtime_scope_stack.back();

            last.insert_def_entry(
              node_func->symbol_ref,
              func_v
            );

            break;
          }
          case NodeType::BLOCK: {
            NodeBlock* node_block = node_cast<NodeBlock*>(node);

            size_t block_size = node_block->block_size();

            if(block_size == 0) {
              return RuntimeEntry(
                RuntimeEntryWhence::IGNORED,
                Null()
              );
            }

            for(size_t i = 0; i < block_size - 1; i++) {
              evaluateNode(
                node_block->at(i).get()
              ); // NOTE: RuntimeEntry IGNORED - FOR NOW

            }

            // NOTE: INSTEAD OF DOING:
            // Value result;
            // for (...)  {
            //  result = eval(...)
            // }
            // return result;
            // DO THE FOLLOWING (with block_size-1) AS THE ABOVE IS THE UNNECESARY MOVE ASSIGNMENT

            Value result = evaluateNode(
              node_block->at(block_size - 1).get()
            ).val;

            return RuntimeEntry(
              RuntimeEntryWhence::TOP_LEVEL,
              std::move(result)
            );

          }
          // START: OPERATORS
          case NodeType::OP_ADDITIVE: {

            NodeAdditive *node_additive = node_cast<NodeAdditive *>(node);

            // NOTE: MAKING SURE TO EVALUATE FROM LEFT TO RIGHT
            RuntimeEntry left = evaluateNode(node_additive->left.get());
            RuntimeEntry right = evaluateNode(node_additive->right.get());
            // NOTE: In case of left or right error handling or simliar - having it as RuntimeEntry

            // Preventing the copy with using (const ref&) of val
            Value result = plus(
              node_additive->token, // TODO: Make an actual error message from the node token
              left.val,
              right.val
            );

            return RuntimeEntry(
              RuntimeEntryWhence::IGNORED,
              std::move(result)
            );
          }
          case NodeType::OP_MULTIPLY: {
            NodeMultiply *node_multiply = node_cast<NodeMultiply *>(node);

            // NOTE: MAKING SURE TO EVALUATE FROM LEFT TO RIGHT
            RuntimeEntry left = evaluateNode(node_multiply->left.get());
            RuntimeEntry right = evaluateNode(node_multiply->right.get());
            // NOTE: In case of left or right error handling or simliar - having it as RuntimeEntry

            // Preventing the copy with using (const ref&) of val
            Value result = multiply(
              node_multiply->token, // TODO: Make an actual error message from the node token
              left.val,
              right.val
            );

            return RuntimeEntry(
              RuntimeEntryWhence::IGNORED,
              std::move(result)
            );

          }
          // END: OPERATORS
          case NodeType::CONST_NUM: {
            NodeNum* node_num = node_cast<NodeNum*>(node);
            num_type num_val = node_num->num_val;

            return RuntimeEntry(
              RuntimeEntryWhence::IGNORED,
              Value(makeNumber(num_val))
            );

          }
          case NodeType::CONST_ID: {
            NodeId* node_id = node_cast<NodeId *> (node);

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

            // TODO: WRITE THIS LOOP AS POINTER INCREMENT AND DECREMENT FOR BETTER/EXTRA PERFORMANCE - CONFIRM THAT THIS IS THE CASE FOR RBEGIN() SO THAT THERE IS A PERFORMANCE IMPROVEMENT
            // See: https://en.cppreference.com/cpp/container/vector/rbegin
            for(size_t i = runtime_scope_stack.size(); i > 0; i--) {
              RuntimeScopeFrame& runtime_scope = runtime_scope_stack[i - 1];
              scope_table::iterator def_entry = runtime_scope.find(node_id->symbol_ref);

              // The first variable found wins.
              if(def_entry != runtime_scope.out_of_reach()) {
                return RuntimeEntry(
                  RuntimeEntryWhence::IGNORED,
                  def_entry->second
                );
              }
            }

            // TODO: Throw "NOT DEFINED" at runtime. However, we are looking to move the variable lookup to happen during the static compilation stage (at compile-time).

            break;
          }
          case NodeType::MEMBER_ACCESS: {
            NodeGetMember *node_member = node_cast<NodeGetMember*>(node);

            const Value& obj = evaluateNode(
              node_member->obj_or_expr.get()
            ).val;

            NodeId* member_id = node_cast<NodeId *> (node_member->member_identifier.get());

            Value accessed = getMember(node_member->token, obj, member_id->symbol_ref);

            return RuntimeEntry(
              RuntimeEntryWhence::IGNORED,
              std::move(accessed)
            );
          }

          case NodeType::CALL_FUNC: {
             NodeFuncCall* node_func_call = node_cast<NodeFuncCall *>(node);

             const Value& callee = evaluateNode(node_func_call->callee.get()).val;

             std::vector<Value> args;

             ListType *list = node_cast<ListType *>(node_func_call->args.get());

             args.reserve(list->size());

             // Evaluate Function Arguments - left to right
             for(auto start = list->begin(); start != list->end(); start++) {
                Value&& arg_value = evaluateNode((*start).get()).val;

                args.push_back(std::move(arg_value));

             }

             Value function_evaluated = callFunc(node_func_call->token, callee, args);

             return RuntimeEntry(
              RuntimeEntryWhence::IGNORED,
              std::move(function_evaluated)
             );
          }
          case NodeType::RETURN: {
            NodeReturn *node_return = node_cast<NodeReturn *>(node);

            Value&& expr = evaluateNode(node_return->expression.get()).val;

            return RuntimeEntry(
              RuntimeEntryWhence::RETURN,
              std::move(expr)
            );
          }
          default: {
            break;
          }
        }

        return RuntimeEntry(
            RuntimeEntryWhence::IGNORED,
            Null()
        );

      }

      // Note: Must be defined here due to the recursive (runtime) evaluation of the FuncDef parsed and stored in-memory by the the Parser
      // using ast_eval_func_args = const std::vector<Value>&;
      inline Value callFunc(const LexAnalysis::Token& token, const Value& value, func_args args) {
        ValueType t = value.type;

        switch(t) {
            case ValueType::FunctionBind: {
                const FunctionBind& function_bind = value.function_bind;

                // TODO: HANDLE MESSAGE BY THROWING AN EXCEPTION and message
                assert(function_bind.function_bind_p != nullptr);

                return function_bind.invoke("", args);
            }
            case ValueType::Function: {
                ObjFunction* func = value.func;

                // TODO: HANDLE MESSAGE BY THROWING AN EXCEPTION and message
                assert(func->func_ptr != nullptr);

                return func->call(args);
            }
            case ValueType::AstRuntimeFuncDef: {
              // std::cout << "AstRuntime FUNC HIT" << std::endl;

              ObjAstRuntimeFuncDef* func = obj_cast<ObjAstRuntimeFuncDef*>(
                value.obj.get_ptr()
              );

              NodeFunction* runtime_func = node_cast<NodeFunction*>(
                func->ast_node
              );

              ListType *params = runtime_func->params.get();

              // TODO: Throw an exception for the invalid number of arguments passed
              assert(params->size() == args.size());

              auto args_start = args.begin();

              // Building up the scope for the function called so that the function can look up its local variable
              // e.g. func func1(arg1, arg2)
              {

                RuntimeScopeFrame runtime_scope_frame = RuntimeScopeFrame(RuntimeScopeWhence::FUNCTION);

                for(auto start = params->begin(); start != params->end(); start++) {
                  NodeId* node_id = node_cast<NodeId*>(start->get());

                  assert(node_id->symbol_ref != 0);

                  // TODO: At some point, we must address the performance issue of "args + scope" double copying - vector insert + hash table insert
                  runtime_scope_frame.insert_def_entry(
                    node_id->symbol_ref,
                    *args_start // Evaluated Argument
                  );

                  args_start++;

                }

                // Push the function runtime_scope as the current scope. See how the "NodeType::CONST_ID" is looked up - by the outer scope.
                push_runtime_scope(std::move(runtime_scope_frame));

              }

              ListType *body = runtime_func->body.get();

              Value ret_value = Null(); // By default, Return Null - no-return functions
              // Dispatching the function
              for(auto start = body->begin(); start != body->end(); start++) {
                RuntimeEntry runtime_entry = evaluateNode(
                  start->get()
                );

                if(runtime_entry.whence == RuntimeEntryWhence::RETURN) {
                  ret_value = runtime_entry.val;
                  break; // First return wins.
                }

              }

              // Done with the function scope with its return value copied into ret_value + reference counting.
              // Note that this is "stack[-1].push(ret_value)" for the stack machnine

              pop_runtime_scope();

              return ret_value;

              // return evaluateNode(runtime_func->body.get()).val;

            }
            default: {
                break;
            }
        }

        // TODO: THROW: NOT A FUNCTION
        return Value(Null());

    }

  };


}

#endif
