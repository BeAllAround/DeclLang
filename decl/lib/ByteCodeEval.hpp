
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


// While Decl in active development, we need to make sure these are defined. Of course, we need to turn them off for benchmarking purposes.
#define COMPILE_ERROR(msg) _Pragma(#msg)
#define TRIGGER_ERROR() _Pragma("GCC error \"DECL_BYTE_CODE_EVAL_DEBUGGING_ENABLED_ MUST BE DEFINED FOR DEVELOPMENT TESTING\"")


#ifndef DECL_DEBUGGING_OVERRIDE
#ifndef DECL_BYTE_CODE_EVAL_DEBUGGING_ENABLED_
TRIGGER_ERROR();
#endif
#endif

#ifdef DECL_DEBUGGING_OVERRIDE
#ifdef DECL_BYTE_CODE_EVAL_DEBUGGING_ENABLED_
TRIGGER_ERROR();
#endif
#endif



#ifdef DECL_BYTE_CODE_EVAL_DEBUGGING_ENABLED_
#define assert_dbg assert
#else
#define assert_dbg(x) (void)(x)
#endif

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

              return makeNumber(left.num.n + right.num.n);
          }
          case ValueType::String: {
               if(right.type != ValueType::String) {
                  throw RuntimeException(
                    "Right operand not a number at " + std::to_string(token.get_line()) // TODO: PUT TOGETHER A BETTER ERROR MESSAGE
                  );
                }

                ObjString* str_a = obj_cast<ObjString*>(left.obj.get_ptr());
                ObjString* str_b = obj_cast<ObjString*>(right.obj.get_ptr());

                Context* context = str_a->context;

                String con;

                con.reserve(str_a->size() + str_b->size());

                for(char c : str_a->base_string()) {
                    con += c;
                }

                for(char c : str_b->base_string()) {
                    con += c;
                }

                return context->makeString(
                    std::move(con)
                );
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

  inline Value subtract(const LexAnalysis::Token& token, const Value& left, const Value& right) {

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
              return makeNumber(
                left.num.n - right.num.n
              );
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

  inline Value divide(const LexAnalysis::Token& token, const Value& left, const Value& right) {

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

              return makeNumber(
                left.num.n / right.num.n
              );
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


  inline Value equalTo(const LexAnalysis::Token& token, const Value& left, const Value& right) {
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

              return makeBoolean(left.num.n == right.num.n);
          }
          case ValueType::String: {
               if(right.type != ValueType::String) {
                  throw RuntimeException(
                    "Right operand not a number at " + std::to_string(token.get_line()) // TODO: PUT TOGETHER A BETTER ERROR MESSAGE
                  );
                }

                ObjString* str_a =  obj_cast<ObjString*>(left.obj.get_ptr());
                ObjString* str_b =  obj_cast<ObjString*>(right.obj.get_ptr());

                return makeBoolean(
                    str_a->base_string() == str_b->base_string()
                );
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

      return makeBoolean(false);
  }

  inline Value notEqualTo(const LexAnalysis::Token& token, const Value& left, const Value& right) {
      ValueType t = left.type;

      switch(t) {
          case ValueType::Boolean: {
              if(right.type != ValueType::Boolean) {
                return makeBoolean(true);
              }

              return makeBoolean(
                left.boolean._bool != right.boolean._bool
              );
          }
          case ValueType::Null: {
              break;
          }
          case ValueType::Number: {
              if(right.type != ValueType::Number) {
                 return makeBoolean(true);
                 /*
                  throw RuntimeException(
                    "Right operand not a number at " + std::to_string(token.get_line()) // TODO: PUT TOGETHER A BETTER ERROR MESSAGE
                  );
                 */
              }

              return makeBoolean(left.num.n != right.num.n);
          }
          case ValueType::String: {

              if(right.type != ValueType::String) {
                return makeBoolean(false);
              }

              ObjString* str_a = obj_cast<ObjString*>(left.obj.get_ptr());
              ObjString* str_b = obj_cast<ObjString*>(right.obj.get_ptr());


              return makeBoolean(
                str_a->base_string() != str_b->base_string()
            );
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

      return makeBoolean(false);
  }

  inline Value lessThan(const LexAnalysis::Token& token, const Value& left, const Value& right) {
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

              return makeBoolean(left.num.n < right.num.n);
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

      return makeBoolean(false);
  }

  inline Value greaterThan(const LexAnalysis::Token& token, const Value& left, const Value& right) {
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

              return makeBoolean(left.num.n > right.num.n);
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

      return makeBoolean(false);
  }


  inline Value lessThanequalTo(const LexAnalysis::Token& token, const Value& left, const Value& right) {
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

              return makeBoolean(left.num.n <= right.num.n);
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

      return makeBoolean(false);
  }

  inline Value greaterThanequalTo(const LexAnalysis::Token& token, const Value& left, const Value& right) {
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

              return makeBoolean(left.num.n >= right.num.n);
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

      return makeBoolean(false);
  }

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
                assert(func->get_func_ptr() != nullptr);

                return func->call(args);
            }
            default: {
                break;
            }
        }

        // TODO: THROW: NOT A FUNCTION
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
                ObjHashTable* obj_hash_table = obj_cast<ObjHashTable*>(value.obj.get_ptr());

                MemberFunctions::offset_table& hash_table_members = obj_hash_table->context->member_functions.hash_table_members;

                MemberFunctions::offset_table::iterator entry = hash_table_members.find(member_offset);

                if(entry != hash_table_members.end()) {
                    return FunctionBind(value.obj, entry->second);
                }

                // TODO: THROW message?
                // return FunctionBind();
                return Null();
            }
            case ValueType::Namespace: {
                ObjNamespace* obj_namespace = obj_cast<ObjNamespace*>(value.obj.get_ptr());

                namespace_look_up_table::iterator entry = obj_namespace->find(member_offset);

                if(entry != obj_namespace->end()) {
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

    inline Value getSubscript(const LexAnalysis::Token& token, const Value& value, const Value& index) {

        ValueType t = value.type;

        switch(t) {
            case ValueType::String: {
                if(index.type != ValueType::Number) {
                    throw RuntimeException("Index not a Number");
                }

                // TODO: CAST TO SIZE_T ?
                size_t index_num = index.num.n;

                ObjString* obj_string = obj_cast<ObjString*>(value.obj.get_ptr());

                Value str = obj_string->context->makeString(
                    String()
                );

                obj_cast<ObjString*>(
                    str.obj.get_ptr()
                )->append(
                    obj_string->base_string()[index_num]
                );


                return str;

            }
            case ValueType::Array: {
                ObjArray* obj_arr = obj_cast<ObjArray*>(value.obj.get_ptr());

                if(index.type != ValueType::Number) {
                    throw RuntimeException("Index not a Number");
                }

                // TODO: CAST TO SIZE_T ?
                num_type index_num = index.num.n;

                if(index_num >= obj_arr->size()) {
                    throw RuntimeException("Index not within the Array Range");
                }

                return obj_arr->at(index_num);

            }
            case ValueType::HashTable: {
                ObjHashTable* obj_hash_table = obj_cast<ObjHashTable*>(value.obj.get_ptr());

                /*
                // TODO:
                if(index.type != ValueType::Number) {
                    throw RuntimeException("This type is NOT hashable.");
                }
                */

                
                Value value_stored = obj_hash_table->get_value(index);

                return value_stored;
            }
            default: {
                // TODO: THROW message
                break;
            }
        }

        return Null();

    }

    inline Value storeMember(const LexAnalysis::Token& token, const Value& value, size_t member_offset, const Value& to_store) {
        ValueType t = value.type;

        switch(t) {
            case ValueType::Namespace: {
                ObjNamespace* obj_namespace = value._cast_namespace_ptr();

                // namespace_table.insert({member_offset, to_store});
                obj_namespace->insert(member_offset, to_store);

                // return Null();
                return to_store;
            }
            default: {
                // TODO: throw exception or assert?
                break;
            }
        }

        return Null();

    }

    inline Value storeSubscript(const LexAnalysis::Token& token, const Value& value, const Value& index, const Value& to_store) {
        ValueType t = value.type;

        switch(t) {
            case ValueType::Array: {
                ObjArray* obj_arr = obj_cast<ObjArray*>(value.obj.get_ptr());

                if(index.type != ValueType::Number) {
                    throw RuntimeException("Index not a Number");
                }

                // TODO: CAST TO SIZE_T ?
                num_type index_num = index.num.n;

                if(index_num >= obj_arr->size()) {
                    throw RuntimeException("Index RuntimeError: Array not large enough");
                }

                obj_arr->insert(index_num, to_store);

                return to_store;
            }

            case ValueType::HashTable: {
                ObjHashTable* obj_hash_table = obj_cast<ObjHashTable*>(value.obj.get_ptr());

                /*
                TODO:
                if(index.type != ValueType::Number) {
                    throw RuntimeException("This type is NOT hashable.");
                }
                */

                
                Value value_stored = obj_hash_table->insert(index, to_store);

                return value_stored;
            }
            default: {
                // TODO: throw exception or assert?
                break;
            }
        }

        return Null();

    }


    inline Value logicalNot(const LexAnalysis::Token& token, const Value& value) {
        ValueType t = value.type;

        switch(t) {
            case ValueType::Number: {
                return makeBoolean(!value.num.n);
            }
            case ValueType::Boolean: {
                return makeBoolean(!value.boolean._bool);
            }
            default: {
                break;
            }
        }

        return makeBoolean(false);

    }


  inline bool valueAsPrimitiveBoolean(const Value& value) {
    return valueAsBoolean(value).boolean._bool;
  }

} // namespace ByteCodeEval

namespace ByteCodeEval {

  // THE ENUM THAT USED TO IDENTIFY A SCOPE FROM THE std::vector<RuntimeScopeFrame> runtime_scope_stack
  enum class RuntimeScopeWhence {
    TOP_LEVEL, // Main Scope (Global) variables, functions, and built-in vars, namespaces and functions
    FUNCTION,

    WHILE,

    IF,
    ELSE_IF,
    ELSE,

    TRY,
    CATCH,

    Invalid, // Default Value
  };

  // Scope_table is used for definitions/declarations of variables and function definitions
  // YIKES: Decl keyword is a bit ambigious since you are both declaring and definiting a variable ...
  using scope_table = hash_map<size_t, Value>;

  class RuntimeScopeFrame {
    public:
      RuntimeScopeWhence scope_whence {RuntimeScopeWhence::Invalid};
      scope_table scope;

      // Used for the while block to idenfity where we jump to once the break or continue keyword is executed. This method is highly ineffecient since it involves scope unwinding until we get to the first while block to break out of.
      ByteCodePtr instruction {nullptr};

      RuntimeScopeFrame() = default;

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

      /*
      // TODO: FOR OPTIMIZATION
      void insert_def_entry(size_t sym, Value&& value) {
        // TODO: Is scope.insert more efficient?
        scope[sym] = std::move(value);
      }
      */

      scope_table::iterator find(size_t symbol_ref) {
        return scope.find(symbol_ref);
      }

      void set_bytecode_instruction(ByteCodePtr instruction) {
        this->instruction = instruction;
      }

        /*
       // Commenting this out so that we satify the criteria for the implicit move generation of C++11
      // See https://github.com/BeAllAround/DeclLang/blob/develop/Material/README.md
      ~RuntimeScopeFrame() {
        for(auto start = scope.begin(); start != scope.end(); start++) {
            start->second.~Value();

            start->second.~Value();
            start->second.~Value();
            start->second.~Value();
        }
      }
        */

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

    Value& top() {
        return stack.back();
    }

    Value pop_and_ret() {

        assert_dbg(stack.size() != 0);

        // Move it first since the pop invokes the destructor (destroys the value item)
        Value v = std::move(stack.back());

        stack.pop_back();

        return v;
    }

    size_t size() {
        return stack.size();
    }

    void clear() {
        stack.clear();
    }

  };

  // C++ (Implicit Move Generation) - supported since C++11: Check the assembly for it.
  // Implicit Move Generation is applied for all members that are specialized containers considering they are "moveable" as well
  // Inspired by the naming of stack call frame
  // Used for function (section) calls but not for scopes since the if/while and other blocks need separate scopes as well.
  // The terms: scope and block are interchangeable here.
  struct VMFrame {
    StackMachine stack_machine;

    ByteCodeSection* byte_code_section {nullptr};
    ByteCodePtr current_bytecode_pos {nullptr}; // Keeping track of where the execution of a section left off via pointer increment

    VMFrame() = default;

    ByteCodePtr get_start_of_bytecode() {
        return byte_code_section->get_start_of_bytecode();
    }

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

  // Used separately for scopes for any kind of Block - whether that is a FUNCTION, IF_BLOCK, WHILE_BLOCK, etc. Check out RuntimeScopeWhence enumerations for more.
  // The terms: scope and block are interchangeable here.
  using ScopeStack = std::vector<RuntimeScopeFrame>;

  class ByteCodeVM {
    public:

    VMStack vm_stack;
    ScopeStack scope_stack; // Scope-stack unwinding: a separate stack for scopes allows us to easily clean up, unwind, garbage-collect all scopes. Due to the scope unwinding, we are easily return out of functions while garbage collecting all of the previous/nested scopes leading up to that point.

    Value thrown_value {makeNull()};
    bool is_thrown {false};

    #ifdef DECL_BYTE_CODE_EVAL_DEBUGGING_ENABLED_
    Value last_main_value {makeNull()}; // NOTE FOR UNIT TESTING PURPOSES
    #endif

    Context* context {nullptr};


    VMFrame* current_vmframe {nullptr};
    StackMachine* stack_machine {nullptr};

    #ifndef DECL_ENABLE_LARGE_STACKS
    ByteCodeVM() = default;
    #else
    // TODO: Enable for optimization and head start of the program
    // What's the best predefined capacity in this case
    // Should be Solid Optimization for deep recursions, etc.
    // TODO: Benchmark this
    ByteCodeVM() {
        // #define DECL_CALL_STACK_DEPTH 100000
        vm_stack.reserve(DECL_CALL_STACK_DEPTH);
        scope_stack.reserve(DECL_CALL_STACK_DEPTH);
    }
    #endif

    void attach_context(Context* context) {
        this->context = context;
    }

    void set_up_main_section(ByteCodeSection* main_section) {

        assert(
            context != nullptr
        );

        // vm_stack.reserve(100); // See the CAUTION below

        RuntimeScopeFrame main_runtime_scope_frame = RuntimeScopeFrame(RuntimeScopeWhence::TOP_LEVEL);
        VMFrame vmframe;

        vmframe.byte_code_section = main_section;
        vmframe.current_bytecode_pos = main_section->get_start_of_bytecode();

        vm_stack.push_back(
            std::move(vmframe)
        );

        // Setting up Built-in (Global) symbols (functions, variables, etc.)
        Context::BuiltIns& builtsin = context->builtins;

        // TODO: THERE SHOULD BE AN OPTIMIZATION ON BYTECODE LEVEL WHERE BUILT-IN UTILITIES ARE LOOKED UP BY "GLOBAL NAMESPACE" and specify a separate InstructionOpCode
        // We don't wanna be looking up variables by unwinding scopes in reverse. Looking by variables by level
        // IF WE END UP IN A REALLY NESTED SCOPE, THIS UNDOUBTABLY IS A HUGE PERFORMANCE HIT.
        for(auto start = builtsin.scope.begin(); start != builtsin.scope.end(); start++) {
          size_t key_sym = start->first;
          const Value& value = start->second;
          main_runtime_scope_frame.insert_def_entry(key_sym, value);
        }

        scope_stack.push_back(
            std::move(main_runtime_scope_frame)
        );

    }

    void set_up_other_sections(ProgramSegment& program_segment) {
        // Function Sections and skipping the main section since it is set up by set_up_main_section
        for(auto start = program_segment.begin(); start != program_segment.end(); start++) {
            if(start->first == "main") {
                continue;
            }
            this->define_function_or_lambda_section(&start->second);
        }

    }

    void define_function_or_lambda_section(ByteCodeSection* section) {
        assert_dbg(
            vm_stack.size() == 1 && // Main program MUST BE SET UP since this is where the function definitions and built-in definitions reside
            scope_stack.size() == 1 // Definitions reside in the scope_back item
        );

        RuntimeScopeFrame& runtime_scope = scope_stack.back();

        assert_dbg(
            runtime_scope.scope_whence == RuntimeScopeWhence::TOP_LEVEL &&
            (
                section->type == ByteCodeSectionType::FUNC || 
                section->type == ByteCodeSectionType::LAMBDA
            ) 
            &&
            section->ast_node != nullptr
        ); // Ensure it is a Function Section

        if(section->type == ByteCodeSectionType::FUNC) {

            NodeFunction* node_func = node_cast<NodeFunction* >(section->ast_node);

            runtime_scope.insert_def_entry(
                node_func->symbol_ref,
                Value(section)
            );
        }

        if(section->type == ByteCodeSectionType::LAMBDA) {
            NodeLambdaExpression* node_lambda = node_cast<NodeLambdaExpression* >(section->ast_node);

            assert(
                node_lambda->symbol_ref != 0
            );

            runtime_scope.insert_def_entry(
                node_lambda->symbol_ref,
                Value(section)
            );
        }


    }

    void clear_main_program() {
        // Main section of the program is always present at vm_stack.at(0)
        assert_dbg(
            vm_stack.size() == 1 &&
            vm_stack.back().byte_code_section->type == ByteCodeSectionType::MAIN &&
            scope_stack.size() == 1 &&
            scope_stack.back().scope_whence == RuntimeScopeWhence::TOP_LEVEL
        );

        vm_stack.pop_back();
        // This clears and garbage-collects the main program scope/section
        scope_stack.pop_back();
    }

    void clear_current_func_section() {

        // Might not be needed since the Return is NOT POSSIBLE outside of a function at compile at. Just always better to have more asserts
        assert_dbg(
            vm_stack.size() != 0 &&
            is_function_frame(vm_stack.back())
        );

        // Clean up the VMFrame of the function section
        vm_stack.pop_back();

        size_t number_of_scopes_to_clear = 0;

        // This clears and garbage-collects the function scope with all of its nested scopes
        // This is done so that the function can return, still garbage-collect all of its existing/current scopes
        for(size_t i = scope_stack.size(); i > 0; i--) {
            RuntimeScopeFrame& runtime_scope = scope_stack[i - 1];

            // First function scope found wins!
            if(runtime_scope.scope_whence == RuntimeScopeWhence::FUNCTION) {
                number_of_scopes_to_clear++; // Clean up the function scope itself
                break;
            } else {
                number_of_scopes_to_clear++; // Clean up other scopes
            }

        }

        // Clean up and garbabe-collect all of the nested scopes from the back: Unwind and clean up
        for(size_t i = 0; i < number_of_scopes_to_clear; i++) {
            scope_stack.pop_back();
        }


    }


    void execute() {

        while(true) {
            RESUME: {}

            // Introduced in the case of a thrown value/exception
            if(vm_stack.size() == 0) {
                break;
            }

            // CAUTION: Upon the vm_stack reallocation, these pointer addresses are moved and WILL RESULT IN SEGMATION DUMPED unless treated carefully
            // MAKE SURE TO ALWAYS JUMP TO RESUME AFTER ANY MUTATION OF vm_stack such as push_back and similar.
            current_vmframe = &vm_stack.back();
            stack_machine = &current_vmframe->stack_machine;

            // std::cout << "_RESUME" << std::endl;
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
                
                   case InstructionOpCode::Resume: {
                    // Ignored
                    // TODO: Get rid of "Resume" at some point once we have the extensive test coverage
                    break;
                   }
                   case InstructionOpCode::Call: {

                    assert_dbg(
                        bytecode_instruction->ast_node != nullptr
                    );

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

                    // Pop the function callee: function being called
                    Value callee = stack_machine->pop_and_ret();

                    if(callee.type == ValueType::ByteCodeSectionFunc) {
                        ByteCodeSection* func_section = callee.func_section;

                        assert_dbg(
                            func_section->ast_node != nullptr
                        );

                        NodeFunction* node_func = node_cast<NodeFunction*>(
                            func_section->ast_node
                        );

                        ListType *params_list = node_cast<ListType *>(
                            node_func->params.get()
                        );

                        // Making sure that the number of arguments provided match with the callee
                        // TODO: THROW
                        assert_dbg(
                            args.size() == params_list->size()
                        );

                        auto args_start = args.begin();

                        // Building up the scope for the function called so that the function can look up its local variable
                        // e.g. func func1(arg1, arg2)

                        RuntimeScopeFrame runtime_scope_frame = RuntimeScopeFrame(RuntimeScopeWhence::FUNCTION);

                        runtime_scope_frame.set_bytecode_instruction(
                            bytecode_instruction // CALL
                        );

                        for(auto start = params_list->begin(); start != params_list->end(); start++) {
                            NodeId* node_id = node_cast<NodeId*>(start->get());

                            assert_dbg(node_id->symbol_ref != 0);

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


                        // vmframe.stack_machine = StackMachine();
                        // vmframe.stack_machine.stack = StackContainer();

                        current_vmframe->current_bytecode_pos++; // Advance the CALL instruction before any mutation of the vm_stack since it triggers the reallocation

                        vm_stack.push_back(
                            std::move(vmframe)
                        );

                        scope_stack.push_back(
                            std::move(runtime_scope_frame)
                        );

                        // PROVES THE CAUTION ABOVE
                        // stack_machine = &vm_stack.at(0).stack_machine;

                        goto RESUME;

                    } 
                    else if(callee.type == ValueType::Lambda) {
                        ObjLambda* obj_lambda = obj_cast<ObjLambda*>(callee.obj.get_ptr());


                        assert_dbg(
                            obj_lambda->get_lambda_section() != nullptr
                        );

                        ByteCodeSection* lambda_section = obj_lambda->get_lambda_section();

                        NodeLambdaExpression* node_func = node_cast<NodeLambdaExpression*>(
                            lambda_section->ast_node
                        );

                        ListType *params_list = node_cast<ListType *>(
                            node_func->params.get()
                        );

                        // Making sure that the number of arguments provided match with the callee
                        // TODO: THROW
                        assert_dbg(
                            args.size() == params_list->size()
                        );

                        auto args_start = args.begin();

                        // Building up the scope for the function called so that the function can look up its local variable
                        // e.g. func func1(arg1, arg2)

                        // Treat lambdas as regular function calls at runtime.
                        RuntimeScopeFrame runtime_scope_frame = RuntimeScopeFrame(RuntimeScopeWhence::FUNCTION);

                        runtime_scope_frame.set_bytecode_instruction(
                            bytecode_instruction // CALL
                        );

                        for(auto start = params_list->begin(); start != params_list->end(); start++) {
                            NodeId* node_id = node_cast<NodeId*>(start->get());

                            assert_dbg(node_id->symbol_ref != 0);

                            // TODO: At some point, we must address the performance issue of "args + scope" double copying - vector insert + hash table insert
                            runtime_scope_frame.insert_def_entry(
                                node_id->symbol_ref,
                                *args_start // Evaluated Argument
                            );

                            args_start++;

                        }

                        // START: Lambda Scope CAPTURE INSERTION
                        // Copy and captured into the current lambda (function runtime) scope
                        for(auto start = obj_lambda->begin(); start != obj_lambda->end(); start++) {
                            runtime_scope_frame.insert_def_entry(
                                start->first,
                                start->second
                            );
                        }
                        // END: Lambda Scope CAPTURE INSERTION



                        // Building the vmframe for the function CALL execution
                        VMFrame vmframe;

                        vmframe.byte_code_section = lambda_section;
                        vmframe.current_bytecode_pos = lambda_section->get_start_of_bytecode();


                        // vmframe.stack_machine = StackMachine();
                        // vmframe.stack_machine.stack = StackContainer();

                        current_vmframe->current_bytecode_pos++; // Advance the CALL instruction before any mutation of the vm_stack since it triggers the reallocation

                        vm_stack.push_back(
                            std::move(vmframe)
                        );

                        scope_stack.push_back(
                            std::move(runtime_scope_frame)
                        );

                        // PROVES THE CAUTION ABOVE
                        // stack_machine = &vm_stack.at(0).stack_machine;

                        goto RESUME;
                    }
                    else { // Built-in function or function bind, or any Function defined at the API Level.

                        try {

                            Value result = callFunc(node_func_call->token, callee, args);

                            stack_machine->push(
                                result
                            );
                        }
                        catch (const Exception& exception) {

                            Value value_thr = context->makeString(
                                String(exception.message)
                            );

                            simulate_throw_and_unwind(value_thr);

                            goto RESUME;

                        }

                    }


                    break;
                   }

                   case InstructionOpCode::MAKE_LAMBDA: {
                        assert_dbg(
                            bytecode_instruction->ast_node != nullptr
                        );

                        NodeLambdaExpression* node_lambda = node_cast<NodeLambdaExpression*> (bytecode_instruction->ast_node);

                        // Simulate loading the lambda section
                        load_var(node_lambda->symbol_ref, node_lambda->token); // push

                        Value lambda_section = stack_machine->pop_and_ret(); // pop the simulated load_var

                        assert_dbg(
                            lambda_section.type == ValueType::ByteCodeSectionFunc &&
                            lambda_section.func_section != nullptr
                        );

                        ByteCodeSection* lambda_section_ptr = lambda_section.func_section;

                        Value lambda_val = context->makeLambda(lambda_section_ptr);

                        ObjLambda* obj_lambda = obj_cast<ObjLambda*>(lambda_val.obj.get_ptr());

                        // START: LOAD CAPTURES OFF THE STACK | VARIABLE CAPTURES

                        ListType* captured = node_lambda->captured.get();
                        for(auto it = captured->rbegin(); it != captured->rend(); it++) {
                            Value captured_var = stack_machine->pop_and_ret();

                            assert_dbg(
                                it->get()->node_type == NodeType::CONST_ID
                            );

                            NodeId* node_id = node_cast<NodeId*>(it->get());

                            assert_dbg(
                                node_id->symbol_ref != 0
                            );

                            // std::cout << "NODEID::: " << node_id->token.get_val() << std::endl;
                            obj_lambda->insert(node_id->symbol_ref, captured_var);
                        }

                        // END: LOAD CAPTURES OFF THE STACK | VARIABLE CAPTURES


                        stack_machine->push(
                            lambda_val
                        );


                    break;
                   }

                   case InstructionOpCode::LOAD_MEMBER_ID: {

                    assert_dbg(
                        bytecode_instruction->ast_node != nullptr
                    );

                    NodeId* node_id = node_cast<NodeId*>(bytecode_instruction->ast_node);

                    assert_dbg(
                        node_id->symbol_ref != 0
                    );

                    // FIXME: Do NOT use the DECL API Number.
                    // Add AstNode* to the Value union and its respective enum type
                    stack_machine->push(
                        makeNumber(
                            node_id->symbol_ref
                        )
                    );


                    break;

                   }

                   // START: Get/Store Member/Attribute
                   case InstructionOpCode::GET_MEMBER: {
                    Value v_member_offset = stack_machine->pop_and_ret();


                    assert_dbg(
                        v_member_offset.type == ValueType::Number
                    );

                    size_t member_offset = v_member_offset.num.n;

                    assert_dbg(
                        member_offset != 0
                    );

                    assert_dbg(
                        bytecode_instruction->ast_node != nullptr
                    );

                    Value output = getMember(
                        bytecode_instruction->ast_node->token,
                        stack_machine->pop_and_ret(),
                        member_offset
                    );

                    // std::cout << member_offset << std::endl;

                    stack_machine->push(
                        std::move(output)
                    );

                    break;

                   }

                   case InstructionOpCode::STORE_MEMBER: {

                    assert_dbg(
                        bytecode_instruction->ast_node != nullptr
                    );

                    NodeId* id_to_store = node_cast<NodeId*>(bytecode_instruction->ast_node);

                    size_t member_offset = id_to_store->symbol_ref;

                    assert_dbg(
                        member_offset != 0
                    );


                    // Member store: object first, then right-hand side
                    Value result_to_store = stack_machine->pop_and_ret();

                    Value expr_obj = stack_machine->pop_and_ret();


                    stack_machine->push(
                        storeMember(
                            id_to_store->token,
                            expr_obj,
                            member_offset,
                            result_to_store
                        )
                    );


                    break;

                   }
                   // END: Get/Store Member/Attribute

                   // START: Get/Store Subscript (Expression)
                   case InstructionOpCode::GET_SUBSCRIPT: {
                    assert_dbg(
                        bytecode_instruction->ast_node != nullptr
                    );
                    /*
                        LoadVar             arr
                        LoadNumConst        1
                        GET_SUBSCRIPT
                    */
                    // Subscript Expression Evaluated
                    Value subscript_value = stack_machine->pop_and_ret();

                    Value container = stack_machine->pop_and_ret();

                    /*
                    std::cout << "____START\n";
                    printValueLn(std::cout, subscript_value);
                    printValueLn(std::cout, container);
                    */

                    Value output = getSubscript(
                        bytecode_instruction->ast_node->token,
                        container,
                        subscript_value
                    );


                    // Result evaluates and returns the value accessed via subscript
                    stack_machine->push(
                        std::move(output)
                    );

                    break;

                   }

                   case InstructionOpCode::STORE_SUBSCRIPT: {

                    assert_dbg(
                        bytecode_instruction->ast_node != nullptr
                    );


                    Value result_to_store = stack_machine->pop_and_ret();

                    Value subscript_expr = stack_machine->pop_and_ret();


                    Value expr_obj = stack_machine->pop_and_ret();





                    // Result evaluates and returns the value stored/assigned via subscript
                    stack_machine->push(
                        storeSubscript(
                            bytecode_instruction->ast_node->token,
                            expr_obj,
                            subscript_expr,
                            result_to_store
                        )
                    );


                    break;

                   }

                   // END: Get/Store Subscript (Expression)



                   // START: TRY/CATCH SCOPE

                   // "Simulating" throw with the stack unwinding of VM Frames and Scopes
                   case InstructionOpCode::THROW: {

                    Value value_thr = stack_machine->pop_and_ret();

                    simulate_throw_and_unwind(value_thr);

                    goto RESUME;

                   }

                   case InstructionOpCode::START_TRY_BLOCK: {
                    RuntimeScopeFrame runtime_scope_frame = RuntimeScopeFrame(
                        RuntimeScopeWhence::TRY
                    );

                    runtime_scope_frame.set_bytecode_instruction(
                        bytecode_instruction
                    );

                    scope_stack.push_back(
                        std::move(runtime_scope_frame)
                    );

                    break;
                   }

                   case InstructionOpCode::END_TRY_BLOCK: {

                    // std::cout << current_vmframe->current_bytecode_pos->offset << std::endl;
                    // std::cout << (scope_stack.back().scope_whence == RuntimeScopeWhence::IF) << std::endl;

                    // MUST BE OK due to the linear execution OF LIFO
                    assert_dbg(
                        scope_stack.size() != 0 &&
                        scope_stack.back().scope_whence == RuntimeScopeWhence::TRY
                    );

                    // Clean up and garbage-collect scope of the Try statement
                    scope_stack.pop_back();
                    break;
                   }

                   case InstructionOpCode::TRY_NO_THROW_JUMP: {

                    size_t jump_to = bytecode_instruction->jump_to;

                    assert_dbg(jump_to != 0);

                    current_vmframe->current_bytecode_pos = current_vmframe->get_start_of_bytecode() + jump_to;
                    // Prevent further the advancing of current_bytecode_pos
                    goto RESUME;

                   }

                   case InstructionOpCode::END_CATCH_BLOCK: {

                    // std::cout << current_vmframe->current_bytecode_pos->offset << std::endl;
                    // std::cout << (scope_stack.back().scope_whence == RuntimeScopeWhence::IF) << std::endl;

                    // MUST BE OK due to the linear execution OF LIFO
                    assert_dbg(
                        scope_stack.size() != 0 &&
                        scope_stack.back().scope_whence == RuntimeScopeWhence::CATCH
                    );

                    // Clean up and garbage-collect scope of the Catch statement
                    scope_stack.pop_back();
                    break;
                   }

                   // END: TRY/CATCH SCOPE


                   // START: WHILE SCOPE
                   case InstructionOpCode::START_WHILE_BLOCK: {

                    RuntimeScopeFrame runtime_scope_frame = RuntimeScopeFrame(
                        RuntimeScopeWhence::WHILE
                    );

                    runtime_scope_frame.set_bytecode_instruction(
                        current_vmframe->current_bytecode_pos
                    );

                    scope_stack.push_back(
                        std::move(runtime_scope_frame)
                    );

                    break;
                   }
                   case InstructionOpCode::END_WHILE_BLOCK: {

                    // std::cout << current_vmframe->current_bytecode_pos->offset << std::endl;
                    // std::cout << (scope_stack.back().scope_whence == RuntimeScopeWhence::IF) << std::endl;

                    // MUST BE OK due to the linear execution OF LIFO
                    assert_dbg(
                        scope_stack.size() != 0 &&
                        scope_stack.back().scope_whence == RuntimeScopeWhence::WHILE
                    );

                    // Clean up and garbage-collect scope of the While statement
                    scope_stack.pop_back();
                    break;
                   }

                   case InstructionOpCode::JUMP_WHILE_IF_FALSE: {

                    size_t jump_to = current_vmframe->current_bytecode_pos->jump_to;

                    assert_dbg(jump_to != 0);

                    Value evaluated = stack_machine->pop_and_ret();

                    if(!valueAsPrimitiveBoolean(evaluated)) {
                        current_vmframe->current_bytecode_pos = current_vmframe->get_start_of_bytecode() + jump_to;
                        // Prevent further the advancing of current_bytecode_pos
                        goto RESUME;

                    } 


                    break;
                   }

                   case InstructionOpCode::JUMP_BACKWARDS: {

                    size_t jump_to = current_vmframe->current_bytecode_pos->jump_to;

                    assert_dbg(jump_to != 0);

                    current_vmframe->current_bytecode_pos = current_vmframe->get_start_of_bytecode() + jump_to;
                    // Prevent further the advancing of current_bytecode_pos
                    goto RESUME;

                   }

                   // No additional checks needed since we already check if break is within the while block at compile time
                   case InstructionOpCode::BREAK: {

                    size_t number_of_scopes_to_clear = 0;

                    for(size_t i = scope_stack.size(); i > 0; i--) {
                        RuntimeScopeFrame& runtime_scope = scope_stack[i - 1];

                        if(runtime_scope.scope_whence == RuntimeScopeWhence::WHILE) {

                            assert_dbg(
                                runtime_scope.instruction != nullptr
                            );

                            // THE JUMP TO END_WHILE_BLOCK
                            size_t break_jump_to = runtime_scope.instruction->jump_to;

                            assert_dbg(
                                break_jump_to != 0 // jump_to CAN BE A ZERO and can jump to zero, which would be the ByteCodeSection::get_start_of_bytecode()
                            );

                            current_vmframe->current_bytecode_pos = current_vmframe->get_start_of_bytecode() + break_jump_to;

                            break;
                        }
                        else {
                            number_of_scopes_to_clear++;
                        }
                    }

                    // Clean up and garbabe-collect all of the nested scopes from the back
                    // The Rest of the scopes must be cleaned up due to the END_WHILE_BLOCK BEING THE LINEAR RULE: LIFO (last in, first out)
                    // On top of that, these MUST BE garbage-collected since they are inner (nested) scopes with the "break" keyword "terminating" all of them.
                    for(size_t i = 0; i < number_of_scopes_to_clear; i++) {
                        scope_stack.pop_back();
                    }

                    goto RESUME;

                   }

                   // No additional checks needed since we already check if continue is within the while block at compile time
                   case InstructionOpCode::CONTINUE: {

                    size_t number_of_scopes_to_clear = 0;

                    for(size_t i = scope_stack.size(); i > 0; i--) {
                        RuntimeScopeFrame& runtime_scope = scope_stack[i - 1];

                        if(runtime_scope.scope_whence == RuntimeScopeWhence::WHILE) {

                            assert_dbg(
                                runtime_scope.instruction != nullptr
                            );

                            ByteCodePtr start_while_block_bytecode_instr = runtime_scope.instruction;

                            // Set the current bytecode position to START_WHILE_BLOCK Instruction
                            current_vmframe->current_bytecode_pos = start_while_block_bytecode_instr; 

                            // Clean up the while scope itself since END_WHILE_BLOCK is never reached otherwise.
                            number_of_scopes_to_clear++;

                            break;
                        }
                        else {
                            number_of_scopes_to_clear++;
                        }
                    }

                    // Clean up and garbabe-collect all of the nested scopes in reverse
                    // The Rest of the scopes must be cleaned up due to the END_WHILE_BLOCK BEING THE LINEAR RULE: LIFO (last in, first out)
                    // On top of that, these MUST BE garbage-collected since they are inner (nested) scopes with the "continue" keyword "terminating" all of them.
                    for(size_t i = 0; i < number_of_scopes_to_clear; i++) {
                        scope_stack.pop_back();
                    }

                    goto RESUME;

                   }

                   // END: WHILE SCOPE

                   // START: BRANCH CONDITIONAL INSTRUCTIONS
                   case InstructionOpCode::JUMP_IF_FALSE: {

                    size_t jump_to = current_vmframe->current_bytecode_pos->jump_to;

                    assert_dbg(jump_to != 0);

                    Value evaluated = stack_machine->pop_and_ret();

                    if(!valueAsPrimitiveBoolean(evaluated)) {
                        current_vmframe->current_bytecode_pos = current_vmframe->get_start_of_bytecode() + jump_to;
                        // Prevent further the advancing of current_bytecode_pos
                        goto RESUME;

                    } 


                    break;
                   }

                   case InstructionOpCode::LEAVE_BRANCH_AND_CLEAN_UP: {
                    size_t jump_to = current_vmframe->current_bytecode_pos->jump_to;

                    assert_dbg(jump_to != 0);

                    // MUST BE IF or ELSE IF
                    assert_dbg(
                        scope_stack.size() != 0 &&
                        (
                            scope_stack.back().scope_whence == RuntimeScopeWhence::IF ||
                            scope_stack.back().scope_whence == RuntimeScopeWhence::ELSE_IF
                        )
                    );

                    // MUST POP OFF THE BLOCK SINCE IT JUMPS OVER THE END_IF OR END_ELSE_IF BLOCK/SCOPE
                    scope_stack.pop_back();

                    current_vmframe->current_bytecode_pos = current_vmframe->get_start_of_bytecode() + jump_to;

                    goto RESUME;

                   }


                   case InstructionOpCode::START_IF_BLOCK: {
                    scope_stack.push_back(
                        RuntimeScopeFrame(
                            RuntimeScopeWhence::IF
                        )
                    );
                    break;
                   }
                   case InstructionOpCode::END_IF_BLOCK: {
                    // MUST BE OK due to the linear execution OF LIFO
                    assert_dbg(
                        scope_stack.size() != 0 &&
                        scope_stack.back().scope_whence == RuntimeScopeWhence::IF
                    );

                    // Clean up and garbage-collect scope of the If statement
                    scope_stack.pop_back();
                    break;
                   }

                   case InstructionOpCode::START_ELSE_IF_BLOCK: {
                    scope_stack.push_back(
                        RuntimeScopeFrame(
                            RuntimeScopeWhence::ELSE_IF
                        )
                    );
                    break;
                   }
                   case InstructionOpCode::END_ELSE_IF_BLOCK: {
                    // MUST BE OK due to the linear execution OF LIFO
                    assert_dbg(
                        scope_stack.size() != 0 &&
                        scope_stack.back().scope_whence == RuntimeScopeWhence::ELSE_IF
                    );

                    // Clean up and garbage-collect scope of the If statement
                    scope_stack.pop_back();
                    break;
                   }

                   case InstructionOpCode::START_ELSE_BLOCK: {
                    scope_stack.push_back(
                        RuntimeScopeFrame(
                            RuntimeScopeWhence::ELSE
                        )
                    );
                    break;
                   }
                   case InstructionOpCode::END_ELSE_BLOCK: {
                    // MUST BE OK due to the linear execution OF LIFO
                    assert_dbg(
                        scope_stack.size() != 0 &&
                        scope_stack.back().scope_whence == RuntimeScopeWhence::ELSE
                    );

                    // Clean up and garbage-collect scope of the If statement
                    scope_stack.pop_back();
                    break;
                   }
                   // END: BRANCH CONDITIONAL INSTRUCTIONS

                   case InstructionOpCode::Decl: {

                    assert_dbg(
                        scope_stack.size() != 0
                    );

                    ASTNode* node = current_vmframe->current_bytecode_pos->ast_node;
                    NodeDecl* node_decl = node_cast<NodeDecl*>(node);

                    RuntimeScopeFrame& runtime_scope = scope_stack.back();


                    runtime_scope.insert_def_entry(
                        node_decl->symbol_ref,
                        stack_machine->pop_and_ret()
                    );

                    break;
                   }

                   // Assignment Expression evaluated from right to left.
                   case InstructionOpCode::Assign: {
                    assert_dbg(
                        bytecode_instruction->ast_node != nullptr
                    );

                    ASTNode* node = bytecode_instruction->ast_node;
                    NodeAssignment* node_assign = node_cast<NodeAssignment*>(node);

                    NodeId* node_id = node_cast<NodeId*>(node_assign->left.get());


                    bool var_found = false;
                    // TODO: WRITE THIS LOOP AS POINTER INCREMENT AND DECREMENT FOR BETTER/EXTRA PERFORMANCE - CONFIRM THAT THIS IS THE CASE FOR RBEGIN() SO THAT THERE IS A PERFORMANCE IMPROVEMENT
                    // See: https://en.cppreference.com/cpp/container/vector/rbegin
                    for(size_t i = scope_stack.size(); i > 0; i--) {
                        RuntimeScopeFrame& runtime_scope = scope_stack[i - 1];

                        scope_table::iterator def_entry = runtime_scope.find(node_id->symbol_ref);
                        // The first variable found wins.
                        if(def_entry != runtime_scope.out_of_reach()) {

                            var_found = true;

                            Value val = stack_machine->pop_and_ret();

                            // OK Since it returns the EntryPointer pair :)
                            def_entry->second = val;


                            // Assignment is an expression and needs to be pushed onto the top as it evaluates to the Value assigned.
                            stack_machine->push(
                                std::move(
                                    val
                                )
                            );

                            break;
                        }
                    }

                    // NOTE: Throwing "NOT DEFINED" at runtime. However, we are looking to move the variable lookup to happen during the static compilation stage (at compile-time).
                    if(!var_found) {
                        // TODO: Use node_id to construct this message
                        std::string message = node_id->token.get_val() + " Variable Not defined at " + node_id->token.get_loc();
                        std::cout << message << std::endl;
                        throw RuntimeException(
                            std::move(message)
                        );
                    }



                    break;
                   }

                   case InstructionOpCode::GlobalAssign: {

                    assert_dbg(
                        bytecode_instruction->ast_node != nullptr
                    );

                    ASTNode* node = bytecode_instruction->ast_node;

                    NodeAssignment* node_assign = node_cast<NodeAssignment*>(node);

                    NodeId* node_id = node_cast<NodeId*>(node_assign->left.get());

                    assert_dbg(
                        scope_stack.size() != 0
                    );

                    RuntimeScopeFrame& runtime_scope = scope_stack[0];

                    assert_dbg(
                        runtime_scope.scope_whence == RuntimeScopeWhence::TOP_LEVEL
                    );

                    scope_table::iterator def_entry = runtime_scope.find(node_id->symbol_ref);
                    // The first variable found wins.
                    if(def_entry != runtime_scope.out_of_reach()) {

                        Value val = stack_machine->pop_and_ret();

                        // OK Since it returns the EntryPointer pair :)
                        def_entry->second = val;


                        // Assignment is an expression and needs to be pushed onto the top as it evaluates to the Value assigned.
                        stack_machine->push(
                            std::move(
                                val
                            )
                        );

                    }
                    else {
                        // TODO: Use node_id to construct this message
                        std::string message = node_id->token.get_val() + " Variable Not defined at " + node_id->token.get_loc();
                        std::cout << message << std::endl;
                        throw RuntimeException(
                            std::move(message)
                        );
                    }



                    break;
                   }

                   // This operation pushes the top value of the stack onto the stack. That is why it is a copy.
                   case InstructionOpCode::COPY: {

                    stack_machine->push(
                        stack_machine->top()
                    );


                    break;

                   }

                   case InstructionOpCode::POP_JUMP_IF_TRUE: {

                    size_t jump_to = current_vmframe->current_bytecode_pos->jump_to;


                    assert_dbg(jump_to != 0);

                    Value evaluated = stack_machine->pop_and_ret();

                    if(valueAsPrimitiveBoolean(evaluated)) {
                        current_vmframe->current_bytecode_pos = current_vmframe->get_start_of_bytecode() + jump_to;
                        // Prevent further the advancing of current_bytecode_pos
                        goto RESUME;

                    } 

                    /*
                    // Advance POP_JUMP_IF_TRUE otherwise.
                    else {
                        current_vmframe->current_bytecode_pos++;
                    }
                    */

                    break;

                   }
                   case InstructionOpCode::POP_JUMP_IF_FALSE: {

                    size_t jump_to = current_vmframe->current_bytecode_pos->jump_to;


                    assert_dbg(jump_to != 0);

                    Value evaluated = stack_machine->pop_and_ret();

                    if(!valueAsPrimitiveBoolean(evaluated)) {
                        current_vmframe->current_bytecode_pos = current_vmframe->get_start_of_bytecode() + jump_to;
                        // Prevent further current_bytecode_pos advancing
                        goto RESUME;

                    } 

                    /*
                    // Advance POP_JUMP_IF_FALSE otherwise.
                    else {
                        current_vmframe->current_bytecode_pos++;
                    }
                    */

                    break;

                   }


                   case InstructionOpCode::TERNARY_JUMP_IF_FALSE: {
                    size_t jump_to = current_vmframe->current_bytecode_pos->jump_to;

                    assert_dbg(jump_to != 0);

                    Value evaluated = stack_machine->pop_and_ret();

                    if(!valueAsPrimitiveBoolean(evaluated)) {
                        current_vmframe->current_bytecode_pos = current_vmframe->get_start_of_bytecode() + jump_to;
                        // Prevent further current_bytecode_pos advancing
                        goto RESUME;

                    } 

                    break;
                   }

                   case InstructionOpCode::JUMP: {
                    size_t jump_to = current_vmframe->current_bytecode_pos->jump_to;

                    assert_dbg(jump_to != 0);

                    current_vmframe->current_bytecode_pos = current_vmframe->get_start_of_bytecode() + jump_to;

                    // Prevent further current_bytecode_pos advancing
                    goto RESUME;

                   }

                   case InstructionOpCode::LoadNumConst: {
                        assert_dbg(
                            bytecode_instruction->ast_node != nullptr
                        );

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

                   case InstructionOpCode::LoadStrConst: {
                        assert_dbg(
                            bytecode_instruction->ast_node != nullptr
                        );

                        NodeString* node_str = node_cast<NodeString*>(
                            bytecode_instruction->ast_node
                        );


                        Value value_str = context->makeString(String(
                            node_str->str_val
                        ));

                        stack_machine->push(
                            std::move(value_str)
                        );

                        break;
                    }

                   case InstructionOpCode::LoadNullConst: {
                        assert_dbg(
                            bytecode_instruction->ast_node != nullptr
                        );

                        /*
                        NodeNull* node_null = node_cast<NodeNull*>(
                            bytecode_instruction->ast_node
                        );
                        */

                        stack_machine->push(
                            makeNull()
                        );

                        break;
                    }
                   case InstructionOpCode::LoadTrueConst: {
                        assert_dbg(
                            bytecode_instruction->ast_node != nullptr
                        );

                        /*
                        NodeNull* node_null = node_cast<NodeNull*>(
                            bytecode_instruction->ast_node
                        );
                        */

                        stack_machine->push(
                            makeBoolean(true)
                        );

                        break;
                    }

                   case InstructionOpCode::LoadFalseConst: {
                        assert_dbg(
                            bytecode_instruction->ast_node != nullptr
                        );

                        /*
                        NodeNull* node_null = node_cast<NodeNull*>(
                            bytecode_instruction->ast_node
                        );
                        */

                        stack_machine->push(
                            makeBoolean(false)
                        );

                        break;
                    }

                    // START: Expression Literals
                    case InstructionOpCode::MAKE_HASH_TABLE_EXPR: {
                        assert_dbg(
                            bytecode_instruction->ast_node != nullptr
                        );

                        NodeHashTableExpression* node_expr = node_cast<NodeHashTableExpression*>(
                            bytecode_instruction->ast_node
                        );

                        HashTable hash_table = context->makeHashTable();

                        ObjHashTable* obj_hash_table = obj_cast<ObjHashTable* >(hash_table.obj.get_ptr());

                        std::vector<Value> v;

                        v.reserve(node_expr->keys.get()->size() * 2); // => keys.size() + values.size()

                        for(size_t i = 0; i < node_expr->keys.get()->size(); i++) {
                            Value value = stack_machine->pop_and_ret();
                            Value key = stack_machine->pop_and_ret();


                            v.push_back(key);
                            v.push_back(value);
                        }


                        // Insert in reverse order due to the "8. a duplicate key: the last one wins" unittest/rule
                        // This is done because we need to evaluate keys first and, then, values (left to right).
                        for(auto start = v.rbegin(); start != v.rend(); start++) {
                            Value value = *start;
                            start++;
                            Value key = *start;
                            obj_hash_table->insert(key, value);
                        }

                        stack_machine->push(
                            std::move(hash_table)
                        );


                        break;
                    }

                    case InstructionOpCode::MAKE_ARRAY_EXPR: {
                        assert_dbg(
                            bytecode_instruction->ast_node != nullptr
                        );

                        NodeArrayExpression* node_expr = node_cast<NodeArrayExpression*>(
                            bytecode_instruction->ast_node
                        );

                        Array array = context->makeArray();

                        ObjArray* obj_array = obj_cast<ObjArray* >(array.obj.get_ptr());

                        size_t array_size = node_expr->values.get()->size();

                        // [1, 2, 3] is the length of 3 so the following is an optimization
                        obj_array->reserve(array_size);


                        // Popping gives us values from the back of the stack so make sure to line it in the right order.
                        std::vector<Value> v;

                        v.reserve(array_size);

                        for(size_t i = 0; i < array_size; i++) {
                            Value value = stack_machine->pop_and_ret();

                            v.push_back(
                                std::move(value)
                            );

                        }

                        for(auto it = v.rbegin(); it != v.rend(); it++) {
                            obj_array->push(
                                *it
                            );
                        }



                        stack_machine->push(
                            std::move(array) // Value(Array&&)
                        );


                        break;
                    }

                    // END: Expression Literals


                    // START: VARIABLE LOAD AND LOOKUP
                    case InstructionOpCode::LoadVar: {
                        NodeId* node_id = node_cast<NodeId *> (
                            bytecode_instruction->ast_node
                        );

                        load_var(node_id->symbol_ref, node_id->token);

                        break;
                    }
                    case InstructionOpCode::LoadGlobalVar: {
                        NodeId* node_id = node_cast<NodeId *> (
                            bytecode_instruction->ast_node
                        );

                        global_load_var(
                            node_id->symbol_ref,
                            node_id->token
                        );

                        break;
                    }
                    case InstructionOpCode::CaptureVar: {
                        NodeId* node_id = node_cast<NodeId *> (
                            bytecode_instruction->ast_node
                        );

                        load_var(node_id->symbol_ref, node_id->token);

                        break;
                    }
                    // END: VARIABLE LOAD AND LOOKUP


                    // START: OPERATIONS
                    case InstructionOpCode::EqualsTo: {

                        Value right = stack_machine->pop_and_ret();
                        Value left = stack_machine->pop_and_ret();

                        ASTNode* ast_node = bytecode_instruction->ast_node;

                        /*
                        printValueLn(
                            std::cout,
                            left
                        );
                        printValueLn(
                            std::cout,
                            right
                        );
                        */

                        stack_machine->push(
                            equalTo(
                                ast_node->token,
                                left,
                                right
                            )
                        );

                        break;
                    }

                    case InstructionOpCode::NotEqualTo: {

                        Value right = stack_machine->pop_and_ret();
                        Value left = stack_machine->pop_and_ret();

                        ASTNode* ast_node = bytecode_instruction->ast_node;

                        /*
                        printValueLn(
                            std::cout,
                            left
                        );
                        printValueLn(
                            std::cout,
                            right
                        );
                        */

                        stack_machine->push(
                            notEqualTo(
                                ast_node->token,
                                left,
                                right
                            )
                        );

                        break;
                    }

                    case InstructionOpCode::LessThanEqualTo: {
                        Value right = stack_machine->pop_and_ret();
                        Value left = stack_machine->pop_and_ret();

                        ASTNode* ast_node = bytecode_instruction->ast_node;


                        stack_machine->push(
                            lessThanequalTo(
                                ast_node->token,
                                left,
                                right
                            )
                        );

                        break;
                    }

                    case InstructionOpCode::LessThan: {
                        Value right = stack_machine->pop_and_ret();
                        Value left = stack_machine->pop_and_ret();

                        ASTNode* ast_node = bytecode_instruction->ast_node;


                        stack_machine->push(
                            lessThan(
                                ast_node->token,
                                left,
                                right
                            )
                        );

                        break;
                    }

                    case InstructionOpCode::GreaterThanEqualTo: {
                        Value right = stack_machine->pop_and_ret();
                        Value left = stack_machine->pop_and_ret();

                        ASTNode* ast_node = bytecode_instruction->ast_node;


                        stack_machine->push(
                            greaterThanequalTo(
                                ast_node->token,
                                left,
                                right
                            )
                        );

                        break;
                    }

                    case InstructionOpCode::GreaterThan: {
                        Value right = stack_machine->pop_and_ret();
                        Value left = stack_machine->pop_and_ret();

                        ASTNode* ast_node = bytecode_instruction->ast_node;


                        stack_machine->push(
                            greaterThan(
                                ast_node->token,
                                left,
                                right
                            )
                        );

                        break;
                    }

                    case InstructionOpCode::Add: {
                        // Since the stack machnine pushes and pop, we are rearranging the order of what is left and what is right in the bytecode execution.
                        // This is a HARD REQUIREMENT due to relational operators a < b and a / b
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
                    case InstructionOpCode::Subtract: {
                        // Since the stack machnine pushes and pop, we are rearranging the order of what is left and what is right in the bytecode execution.
                        // This is a HARD REQUIREMENT due to relational operators a < b and a / b
                        Value right = stack_machine->pop_and_ret();
                        Value left = stack_machine->pop_and_ret();

                        ASTNode* ast_node = bytecode_instruction->ast_node;

                        stack_machine->push(
                            subtract(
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

                        assert_dbg(
                            ast_node != nullptr
                        );

                        stack_machine->push(
                            multiply(
                                ast_node->token,
                                left,
                                right
                            )
                        );

                        break;
                    }
                    case InstructionOpCode::Divide: {
                        Value right = stack_machine->pop_and_ret();
                        Value left = stack_machine->pop_and_ret();

                        ASTNode* ast_node = bytecode_instruction->ast_node;

                        assert_dbg(
                            ast_node != nullptr
                        );

                        stack_machine->push(
                            divide(
                                ast_node->token,
                                left,
                                right
                            )
                        );

                        break;
                    }
                    // END: OPERATIONS


                    // START: UNARY OPERATORS

                    case InstructionOpCode::LogicalNot: {
                        assert_dbg(
                            bytecode_instruction->ast_node != nullptr
                        );

                        Value right = stack_machine->pop_and_ret();

                        NodeLogicalNot* node_logical_not = node_cast<NodeLogicalNot*>(
                            bytecode_instruction->ast_node
                        );

                        stack_machine->push(
                            logicalNot(node_logical_not->token, right)
                        );


                        break;
                    }

                    // END: UNARY OPERATORS


                    case InstructionOpCode::Pop_Top: {

                        assert_dbg(
                            "InstructionOpCode::Pop_Top" &&
                            stack_machine->size() != 0
                        );

                        Value val = stack_machine->pop_and_ret();

                        /*
                        if(val.type == ValueType::String) {
                            std::cout << "STR REF COUNT: " <<
                            val.obj.get_ptr()->ref_count() << std::endl;
                        }
                        */

                        #ifdef DECL_BYTE_CODE_EVAL_DEBUGGING_ENABLED_
                        // FOR UNIT TESTING PURPOSES
                        if(
                            current_vmframe->byte_code_section->type == ByteCodeSectionType::MAIN &&
                            current_vmframe->current_bytecode_pos+1 == current_vmframe->get_end_of_bytecode()
                        ) {
                            last_main_value = val;
                        }
                        #endif

                        break;
                    }

                    case InstructionOpCode::Return: {
                        Value val = stack_machine->pop_and_ret(); // The Reference Counter Implementation ensure that the "return" value stays alive after we clean up the the callee vm_stack frame.

                        // It is critical that the stack_machine of the current section must be empty after the final RET pops
                        assert_dbg(
                            stack_machine->size() == 0
                        );

                        // Pop off and destroy the Callee VMFrame and all of the precending scopes
                        // This is OK since the Return is NOT POSSIBLE outside of a function at compile time
                        clear_current_func_section();

                        assert_dbg(
                            vm_stack.size() != 0
                        );

                        // Push the value to the caller stack machine
                        vm_stack.back().stack_machine.push(
                            std::move(val)
                        );

                        goto RESUME;
                    }
                    default: {
                        std::cout << opCodeToReadable(instr_op_code) << std::endl;
                        assert("Invalid Instruction" && 0);
                        break;
                    }
                }

                // Advance
                // NOTE: NOT ADVANCING BY OFFSET FOR THE TIME BEING
                current_vmframe->current_bytecode_pos++;


            } // while(current_bytecode_pos != end())

            // Function/Lambda with no return
            if(is_function_frame(*current_vmframe)) {
                    Value val = makeNull(); // No return function returns null

                    // It is critical that the stack_machine of the current section must be empty after the final RET pops
                    assert_dbg(
                        stack_machine->size() == 0
                    );

                    // Pop off and destroy the Callee VMFrame and all of the precending scopes
                    // This is OK since the Return is NOT POSSIBLE outside of a function at compile time
                    clear_current_func_section();

                    assert_dbg(
                        vm_stack.size() != 0
                    );

                    // Push the value to the caller stack machine
                    vm_stack.back().stack_machine.push(
                        std::move(val)
                    );

                    goto RESUME;
            }


            break; // while(true)
        }

    }

    void global_load_var(size_t sym_ref, const LexAnalysis::Token& token)
    {
        assert_dbg(
            scope_stack.size() != 0
        );

        RuntimeScopeFrame &runtime_scope = scope_stack[0];

        assert_dbg(
            runtime_scope.scope_whence == RuntimeScopeWhence::TOP_LEVEL
        );

        scope_table::iterator def_entry = runtime_scope.find(sym_ref);


        if(def_entry != runtime_scope.out_of_reach()) {
            stack_machine->push(
                // Preserve the object pointer/state by reference-counting it
                // This is an optimization for Strings
                copyAsReference(
                    def_entry->second));
        }
        else {
            std::string message = token.get_val() + " Variable Not defined at " + token.get_loc();
            std::cout << message << std::endl;
            throw RuntimeException(
                std::move(message));
        }

    }

    void load_var(size_t sym_ref, const LexAnalysis::Token& token)
    {
        /*
        // Approach: Name resolution (also called identifier resolution or variable lookup)
        // Walking up the levels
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
        for (size_t i = scope_stack.size(); i > 0; i--)
        {
            RuntimeScopeFrame &runtime_scope = scope_stack[i - 1];
            scope_table::iterator def_entry = runtime_scope.find(sym_ref);

            // The first variable found wins.
            if (def_entry != runtime_scope.out_of_reach())
            {

                var_found = true;

                stack_machine->push(
                    // Preserve the object pointer/state by reference-counting it
                    // This is an optimization for Strings
                    copyAsReference(
                        def_entry->second));
                break;
            }
        }

        // NOTE: Throwing "NOT DEFINED" at runtime. However, we are looking to move the variable lookup to happen during the static compilation stage (at compile-time).
        if (!var_found)
        {
            // TODO: Use node_id to construct this message
            std::string message = token.get_val() + " Variable Not defined at " + token.get_loc();
            std::cout << message << std::endl;
            throw RuntimeException(
                std::move(message));
        }
    }

    bool is_function_frame(const VMFrame& vm_frame) {
            // Lambdas are also treated as functions since they share the same section vm_frame capabilities and requirements.
        return vm_frame.byte_code_section->type == ByteCodeSectionType::FUNC ||
               vm_frame.byte_code_section->type == ByteCodeSectionType::LAMBDA;

    }

    void simulate_throw_and_unwind(const Value& value_thr) {
        // NOTE: NEVER USE current_vmframe since we are consistently mutating vm_stack with "vm_stack.pop_back()" so MAKE SURE TO USE (vm_stack.size() != 0 && vm_stack.back())

        size_t number_of_scopes_to_clear = 0;

        RuntimeScopeFrame runtime_scope_frame_catch;
        bool try_caught = false;

        std::vector<std::string> stack_trace;

        // This clears and garbage-collects the function scope with all of its nested scopes
        // This is done so that the function can return, still garbage-collect all of its existing/current scopes
        // Stack unwinding and garbage collection up to the point the exception can or cannot be caught
        // If it cannot be caught by the tryc/catch block, it unwinds all the way to the TOP_LEVEL (MAIN).
        for(size_t i = scope_stack.size(); i > 0; i--) {
            RuntimeScopeFrame& runtime_scope = scope_stack[i - 1];

            if(runtime_scope.scope_whence == RuntimeScopeWhence::FUNCTION) {
                assert_dbg(
                    vm_stack.size() != 0
                );

                VMFrame& func_vm_frame = vm_stack.back();
                // Scope unwinding MUST MATCH with the VM Frame unwinding
                assert_dbg(
                    is_function_frame(func_vm_frame) &&
                    runtime_scope.instruction != nullptr &&
                    runtime_scope.instruction->ast_node != nullptr
                );

                // START: Stack Trace
                // std::cout << runtime_scope.instruction->ast_node->token.to_string() << std::endl;
                // std::cout << (func_vm_frame.current_bytecode_pos-1)->to_string_readable() << std::endl;
                // END: Stack Trace

                // Pop the function VM frame
                vm_stack.pop_back();

                number_of_scopes_to_clear++;
            }
            // TOP_LEVEL/MAIN. See the set_up_main_section function
            else if(runtime_scope.scope_whence == RuntimeScopeWhence::TOP_LEVEL) {

                assert_dbg(
                    vm_stack.size() != 0
                );

                VMFrame& main_vm_frame = vm_stack.back();

                // Scope unwinding MUST MATCH with the VM Frame unwinding
                assert_dbg(
                    main_vm_frame.byte_code_section->type == ByteCodeSectionType::MAIN
                );

                assert_dbg(
                    main_vm_frame.current_bytecode_pos != nullptr &&
                    main_vm_frame.current_bytecode_pos != vm_stack.back().get_end_of_bytecode()
                );

                // Used for stack trace
                // std::cout << (main_vm_frame.current_bytecode_pos-1)->to_string_readable() << std::endl;

                ASTNode* ast_node = (main_vm_frame.current_bytecode_pos-1)->ast_node;
                
                assert_dbg(
                    ast_node != nullptr
                );

                // Used for stack trace
                // std::cout << "Uncaught exception at: " << ast_node->token.get_loc() << std::endl;


                // Pop the top-level (main) frame
                vm_stack.pop_back();

                is_thrown = true;
                thrown_value = value_thr;

                number_of_scopes_to_clear++;
                break;
            }
            else if(runtime_scope.scope_whence == RuntimeScopeWhence::TRY) {
                assert_dbg(
                    runtime_scope.instruction != nullptr
                );

                assert_dbg(
                    vm_stack.size() != 0
                );

                VMFrame& try_origin_vm_frame = vm_stack.back();
                
                size_t jump_to_the_catch_block = runtime_scope.instruction->jump_to;

                assert_dbg(
                    jump_to_the_catch_block != 0 // Jump CANNOT be 0 in this case
                );

                try_origin_vm_frame.current_bytecode_pos = try_origin_vm_frame.get_start_of_bytecode() + jump_to_the_catch_block;

                // #112 issue
                // Description: Stack Machine does not equal to 0 after an exception is caught in the middle of an expression. All the values, in that stack_machine of where try block is, are still hanging
                // Stack machine must pop off all the items under the throw (extreme) circumstances where all of the frames and scopes are terminated and garbage-collected.
                // This issue was identified by the "Throw in an inner argument: later arguments and outer calls never run" unit test
                try_origin_vm_frame.stack_machine.clear();

                ByteCodePtr catch_instr = try_origin_vm_frame.current_bytecode_pos;

                assert_dbg(
                    catch_instr->ast_node != nullptr
                );

                NodeCatchBlock* catch_node = node_cast<NodeCatchBlock*> (catch_instr->ast_node);

                NodeId* catch_param_id = node_cast<NodeId*>(
                    catch_node->catch_param_id.get()
                );

                assert_dbg(
                    catch_param_id->symbol_ref != 0
                );


                // Advance and consume the START_CATCH_BLOCK
                // This is acceptable since if nothing is thrown, the TRY_NO_THROW_JUMP will never have the START_CATCH_BLOCK INSTRUCTION EXECUTE.
                try_origin_vm_frame.current_bytecode_pos++;

                // START_CATCH_BLOCK
                RuntimeScopeFrame runtime_scope_frame_of_catch = RuntimeScopeFrame(
                    RuntimeScopeWhence::CATCH
                );

                runtime_scope_frame_of_catch.set_bytecode_instruction(
                    catch_instr
                );

                // Building the catch(identifier) scope
                runtime_scope_frame_of_catch.insert_def_entry(
                    catch_param_id->symbol_ref,
                    value_thr
                );


                try_caught = true;
                runtime_scope_frame_catch = std::move(runtime_scope_frame_of_catch);


                // NOTE: MAKE SURE NOT TO FORGET TO CLEAN UP THE TRY_BLOCK ITSELF!
                number_of_scopes_to_clear++;
                break;
            } else {
                number_of_scopes_to_clear++; // Clean up ALL other scopes including nested Catch Scopes/Blocks
            }

        }

        // Clean up and garbabe-collect all of the nested scopes from the back
        for(size_t i = 0; i < number_of_scopes_to_clear; i++) {
            scope_stack.pop_back();
        }

        // Finally, push the catch block given the fact it is caught by the try block
        if(try_caught) {
            scope_stack.push_back(
                std::move(runtime_scope_frame_catch)
            );
        }
    }


  };


} // namespace ByteCodeEval



#endif
