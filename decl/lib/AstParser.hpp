

#ifndef HEADER_DECL_AST_PARSER

#define HEADER_DECL_AST_PARSER

#include <cassert>

#include <iostream>
#include <string>
#include <memory>

#include <deque>

#include <vector>

// #include <decl/lib/AstParserNamespace.hpp>

#include <decl/lib/LexAnalysis.hpp> // MAYBE DO THE FOLLOWING? #include "LexAnalysis.h" as it can be more efficient when looking up headers in the current working directory

#include <decl/lib/DeclAPI.hpp>



// Consider using reinterpret_cast
// TODO: Time it with reinterpret_cast
// ./decl/lib/AstParser.hpp:27:19: error: cannot ‘dynamic_cast’ ‘func->DeclAPI::ObjAstRuntimeFuncDef::ast_node’ (of type ‘void*’) to type ‘class AstParser::NodeFunction*’ (source is not a pointer to clas
// #define node_cast dynamic_cast
#define node_cast reinterpret_cast


// AstParser Namespace Declarations for potentially reusing "ASTNode*" in the DeclAPI namespace for the ASTNode as union member. However, we can just use a void ptr: (void*) and do the cast based on the enum value anyways. However, even using the "ASTNode*" causes the shared_ptr ownership problems IF that ownership matters at all, in which case SmartASTNode is preferable - HOWEVER, GIVEN that the strict shared ownership is not critical at this point, the ptr type is a preference when using a union unless the sizeof(union) is already > sizeof(SmartASTNode) as it takes the size of the largest member. In conclusion, all of the aforementioned MUST be taken into consideration before making a decision.
// NOTE: This is without the "using namespace DeclAPI" so as to avoid the recursive include
namespace AstParser {

  using LexAnalysis::Token;
  using LexAnalysis::TokenType;

  

  class ASTNode;
  class NodeId;
  class NodeMultiply;

  template<class T>
  using ASTPtr = std::unique_ptr<T>;
  // using ASTPtr = std::shared_ptr<T>;

  // This can be done since template type of shared_ptr is ptr*
  using SmartASTNode = ASTPtr<ASTNode>;

  // using ListType = std::deque<SmartASTNode>;
  using ListType = std::vector<SmartASTNode>;
  using SharedParamNode = ASTPtr<ListType>;

  /*
  template <typename... Args>
  SharedParamNode makeSharedParamNode(Args &&...args)
  {
    return std::make_shared<ListType>(std::forward<Args>(args)...);
  }
  */

  #if __cplusplus == 201103L
  template<class T, class ... Args>
  inline std::unique_ptr<T> make_unique (Args&&... args) {
    return std::unique_ptr<T>( new T( std::forward<Args>(args) ... ));
  }
  #endif

  /*
    AstNode -> NodeLiteral -> Num, String, etc.
    AstNode -> NodeExpression -> Multiply, Divide, Subtract
  */

  template<class T, class ... Args>
  inline ASTPtr<T> make_node (Args&&... args) {
    return std::unique_ptr<T>( new T( std::forward<Args>(args) ... ));
    // return std::make_shared<T>(std::forward<Args>(args)...);
  }


  // NOTE: Determine Value Types: Rvalue, lvalue, xvalue
  // This will done by the following criteria: if CONST:NUM -> Rvalue, if ID -> Lvalue (unless specified otherwise), if nodeMultiply -> Rvalue, if nodeSubscribe -> Lvalue etc.
  enum class ValueCategory {
    RVALUE,
    LVALUE,
    XVALUE,
  };

  ValueCategory determineNodeValue(const SmartASTNode&);


  enum class NodeType
  {

    CONST_ID,
    CONST_NUM,
    CONST_STRING,

    // Expressions
    OP_MULTIPLY,
    OP_DIVIDE,
    OP_ADDITIVE,
    OP_SUBTRACT,

    OP_LESS_THAN,
    OP_GREATER_THAN,
    OP_GREATER_THAN_EQUAL_TO,
    OP_LESS_THAN_EQUAL_TO,
    OP_EQUAL_TO,
    OP_NOT_EQUAL_TO,

    OP_LOGICAL_AND,
    OP_LOGICAL_OR,
    OP_LOGICAL_NOT,
    OP_ASSIGNMENT,
    SUM_ASSIGNMENT,

    OP_UNARY_PLUS,
    OP_UNARY_MINUS,


    // Postfix Expressions
    CALL_FUNC,
    MEMBER_ACCESS,
    MEMBER_STORE,

    GET_SUBSCRIPT,
    STORE_SUBSCRIPT,



    // BLOCK OF CODE NODE
    BLOCK,
    WHILE_BLOCK,
    CONDITIONAL_SEQUENCE,
    IF_BLOCK,
    ELSE_IF_BLOCK,
    ELSE_BLOCK,
    FUNCTION,
    DECL,

    // Other Keywords
    CONTINUE,
    BREAK,
    RETURN,

    THROW,
    TRY_CATCH_BLOCK,
    CATCH_BLOCK,

    TRUE,
    FALSE,
    DECL_NULL,


    EXPRESSION_COMMA,


    TERNARY_CONDITIONAL,

    LAMBDA,

    HashTableExpr,
    ArrayExpr,


    INVALID,

  };

}


namespace AstParser {

  // NOTE: APPEND THE DeclAPI namespace to the AstParser when needed
  // NOTE: This will be needed should we ever transition to the decl/lib/AstParserNamespace.hpp refactor
  using namespace DeclAPI; 


  class ASTNode
  {
  public:
    NodeType node_type;
    Token token;

    ASTNode(NodeType, const Token&);

    // Not exactly needed if we only use make_node<Derived>() since make_node already creates a destructor handler (function pointer) with the "derived" type.
    // However, we do keep it for consistency. Virtual allows dynamic_cast since the derived class is polymorphic.
    // Otherwise, reinterpret_cast must be used. For this reason, we defined node_cast macro.
    // For more, see https://uvdn7.github.io/why-you-dont-need-virtual-destructor-with-smart-pointers/
    virtual ~ASTNode() {}
  };


  ASTNode::ASTNode(NodeType _node_type, const Token& token) : node_type{_node_type}, token{token} {}

  ValueCategory determineNodeValue(const SmartASTNode& node) {
    NodeType node_type = node.get()->node_type;

    switch (node_type)
    {
      /*
      case NodeType::CONST_NUM:
      case NodeType::OP_ADDITIVE:
      case NodeType::OP_MULTIPLY:
      case NodeType::OP_DIVIDE:
      {
        return ValueCategory::RVALUE;
      }
      */
      case NodeType::CONST_ID:
      case NodeType::MEMBER_ACCESS: // GetMember/member access is of the LVALUE type since we are using it to transform it into StoreMember. This is done as an optimization in order to avoid the double lookup either that is a hash table or a namespace.
      case NodeType::OP_ASSIGNMENT: // A chaining expression is considered to be LValue as well - since it does actually evalute to an LValue
      case NodeType::GET_SUBSCRIPT: // Subscript access arr[0]
      {
        return ValueCategory::LVALUE;
      }
      default: {
        // return ValueCategory::XVALUE; // NO XVALUE FOR NOW // TODO: HOWEVER, SHOULD WE CALL THIS XVALUE?
        return ValueCategory::RVALUE;
      }

    }

  }


  enum class VarLookUpType {
    LOCAL,
    GLOBAL,
  };

  struct VarSlot {
    // (depth, index)
    size_t scope_inx { 0 };

    size_t var_inx = { 0 };

    bool slot_found { false }; // This means variable is not defined


  };

  class NodeId : public ASTNode
  {

  public:

    VarSlot var_slot;

    size_t symbol_ref {0}; // NOTE: If symbol_ref is zero, that means it is NOT ASSIGNED SINCE THE SYMBOL INCREMENTAL STARTS FROM 1

    VarLookUpType look_up_type {VarLookUpType::LOCAL}; // Local By Default

    // TODO: Token&& for performance
    NodeId(const Token& token) : ASTNode(NodeType::CONST_ID, token) {}

    void set_symbol_ref(size_t symbol_ref) {
      this->symbol_ref = symbol_ref;
    }

    void set_var_slot(VarSlot&& slot) {
      var_slot = std::move(slot);
    }

  };

  class NodeNum : public ASTNode
  {

  public:

    num_type num_val { 0 }; // TODO: DO Number num_val {0}; MAYBE?

    NodeNum(const Token& token) : ASTNode(NodeType::CONST_NUM, token) {}


    void set_num(const num_type& num) {
      this->num_val = num;
    }

  };

  class NodeString : public ASTNode
  {

  public:

    std::string str_val; // TODO: class String?

    NodeString(const Token& token) : ASTNode(NodeType::CONST_STRING, token) {}


    void set_str(std::string&& str) {
      str_val = std::move(str);
    }

  };

  class NodeAdditive : public ASTNode
  {

  public:
    // Parameter Nodes is essentially supposed to represent a Binary Tree with left and right but it is more flexible as we can insert more than two nodes on one level
    // It also represents the function arguments from left-to-right for the given expression
    // SharedParamNode param_nodes;
    SmartASTNode left;
    SmartASTNode right;

    NodeAdditive(const Token& token) : ASTNode(NodeType::OP_ADDITIVE, token)
    {
    }

    void insert_left(SmartASTNode && ast_node)
    {
      left = std::move(ast_node);
      // ListType* p_param_nodes = param_nodes.get();

      // TODO: Write a macro
      // p_param_nodes->push_front(ast_node);
    }

    void insert_right(SmartASTNode &&ast_node)
    {
      right = std::move(ast_node);
      /*
      ListType *p_param_nodes = param_nodes.get();

      p_param_nodes->push_back(ast_node);
      */
    }
  };

  class NodeSubtract : public ASTNode
  {

  public:
    SmartASTNode left;
    SmartASTNode right;

    NodeSubtract(const Token& token) : ASTNode(NodeType::OP_SUBTRACT, token) {}

    void insert_left(SmartASTNode &&ast_node)
    {
      left = std::move(ast_node);
    }

    void insert_right(SmartASTNode &&ast_node)
    {
      right = std::move(ast_node);
    }
  };

  class NodeMultiply : public ASTNode
  {

  public:
    SmartASTNode left;
    SmartASTNode right;

    NodeMultiply(const Token& token) : ASTNode(NodeType::OP_MULTIPLY, token)
    {
    }

    void insert_left(SmartASTNode &&ast_node)
    {
      left = std::move(ast_node);
    }

    void insert_right(SmartASTNode &&ast_node)
    {
      right = std::move(ast_node);
    }
  };

  class NodeDivide : public ASTNode
  {

  public:
    SmartASTNode left;
    SmartASTNode right;

    NodeDivide(const Token& token) : ASTNode(NodeType::OP_DIVIDE, token)
    {
    }

    void insert_left(SmartASTNode &&ast_node)
    {
      left = std::move(ast_node);
    }

    void insert_right(SmartASTNode &&ast_node)
    {
      right = std::move(ast_node);
    }

  };

  class NodeLessThan : public ASTNode
  {

  public:
    SmartASTNode left;
    SmartASTNode right;

    NodeLessThan(const Token& token) : ASTNode(NodeType::OP_LESS_THAN, token)
    {
    }

    void insert_left(SmartASTNode &&ast_node)
    {
      left = std::move(ast_node);
    }

    void insert_right(SmartASTNode &&ast_node)
    {
      right = std::move(ast_node);
    }

  };

  class NodeGreaterThan : public ASTNode
  {

  public:
    SmartASTNode left;
    SmartASTNode right;

    NodeGreaterThan(const Token& token) : ASTNode(NodeType::OP_GREATER_THAN, token)
    {
    }

    void insert_left(SmartASTNode &&ast_node)
    {
      left = std::move(ast_node);
    }

    void insert_right(SmartASTNode &&ast_node)
    {
      right = std::move(ast_node);
    }

  };

  class NodeGreaterThanEqualTo : public ASTNode
  {

  public:
    SmartASTNode left;
    SmartASTNode right;

    NodeGreaterThanEqualTo(const Token& token) : ASTNode(NodeType::OP_GREATER_THAN_EQUAL_TO, token)
    {
    }

    void insert_left(SmartASTNode &&ast_node)
    {
      left = std::move(ast_node);
    }

    void insert_right(SmartASTNode &&ast_node)
    {
      right = std::move(ast_node);
    }

  };

  class NodeLessThanEqualTo : public ASTNode
  {

  public:
    SmartASTNode left;
    SmartASTNode right;

    NodeLessThanEqualTo(const Token& token) : ASTNode(NodeType::OP_LESS_THAN_EQUAL_TO, token)
    {
    }

    void insert_left(SmartASTNode &&ast_node)
    {
      left = std::move(ast_node);
    }

    void insert_right(SmartASTNode &&ast_node)
    {
      right = std::move(ast_node);
    }

  };

  class NodeEqualTo : public ASTNode
  {

  public:
    SmartASTNode left;
    SmartASTNode right;

    NodeEqualTo(const Token& token) : ASTNode(NodeType::OP_EQUAL_TO, token)
    {
    }

    void insert_left(SmartASTNode &&ast_node)
    {
      left = std::move(ast_node);
    }

    void insert_right(SmartASTNode &&ast_node)
    {
      right = std::move(ast_node);
    }

  };

  class NodeNotEqualTo : public ASTNode
  {

  public:
    SmartASTNode left;
    SmartASTNode right;

    NodeNotEqualTo(const Token& token) : ASTNode(NodeType::OP_NOT_EQUAL_TO, token)
    {
    }

    void insert_left(SmartASTNode &&ast_node)
    {
      left = std::move(ast_node);
    }

    void insert_right(SmartASTNode &&ast_node)
    {
      right = std::move(ast_node);
    }

  };

  class NodeLogicalAnd : public ASTNode
  {

  public:
    SmartASTNode left;
    SmartASTNode right;

    NodeLogicalAnd(const Token& token) : ASTNode(NodeType::OP_LOGICAL_AND, token)
    {
    }

    void insert_left(SmartASTNode &&ast_node)
    {
      left = std::move(ast_node);
    }

    void insert_right(SmartASTNode &&ast_node)
    {
      right = std::move(ast_node);
    }

  };

  class NodeLogicalOr : public ASTNode
  {

  public:
    SmartASTNode left;
    SmartASTNode right;

    NodeLogicalOr(const Token& token) : ASTNode(NodeType::OP_LOGICAL_OR, token)
    {
    }

    void insert_left(SmartASTNode &&ast_node)
    {
      left = std::move(ast_node);
    }

    void insert_right(SmartASTNode &&ast_node)
    {
      right = std::move(ast_node);
    }

  };

  class NodeLogicalNot : public ASTNode
  {
  public:
    SmartASTNode expression;

    NodeLogicalNot(const Token& token) : ASTNode(NodeType::OP_LOGICAL_NOT, token)
    {
    }

    void set_expression(SmartASTNode &&ast_node)
    {
      expression = std::move(ast_node);
    }

  };

  class NodeUnaryMinus : public ASTNode
  {
  public:
    SmartASTNode expression;

    NodeUnaryMinus(const Token& token) : ASTNode(NodeType::OP_UNARY_MINUS, token)
    {
    }

    void set_expression(SmartASTNode &&ast_node)
    {
      expression = std::move(ast_node);
    }

  };

  class NodeUnaryPlus : public ASTNode
  {
  public:
    SmartASTNode expression;

    NodeUnaryPlus(const Token& token) : ASTNode(NodeType::OP_UNARY_PLUS, token)
    {
    }

    void set_expression(SmartASTNode &&ast_node)
    {
      expression = std::move(ast_node);
    }

  };

  class NodeAssignment : public ASTNode
  {
  public:
    SmartASTNode left;
    SmartASTNode right;

    NodeAssignment(const Token& token) : ASTNode(NodeType::OP_ASSIGNMENT, token)
    {
    }

    void insert_left(SmartASTNode &&ast_node)
    {
      left = std::move(ast_node);
    }

    void insert_right(SmartASTNode &&ast_node)
    {
      right = std::move(ast_node);
    }

  };

  class NodeSumAssignment : public ASTNode
  {
  public:
    SmartASTNode left;
    SmartASTNode right;

    NodeSumAssignment(const Token& token) : ASTNode(NodeType::SUM_ASSIGNMENT, token)
    {
    }

    void insert_left(SmartASTNode &&ast_node)
    {
      left = std::move(ast_node);
    }

    void insert_right(SmartASTNode &&ast_node)
    {
      right = std::move(ast_node);
    }

  };


  class NodeFuncCall : public ASTNode
  {
  public:
    SmartASTNode callee;
    SharedParamNode args;

    NodeFuncCall(const Token& token) : ASTNode(NodeType::CALL_FUNC, token)
    {
      args = make_node<ListType>();
    }

    void set_callee(SmartASTNode &&ast_node)
    {
      callee = std::move(ast_node);
    }

    void add_arg(SmartASTNode &&ast_node)
    {
      (args.get())->push_back(
        std::move(ast_node)
      );
    }

  };


  class NodeGetMember : public ASTNode
  {
    public:
      SmartASTNode obj_or_expr;
      SmartASTNode member_identifier;

      NodeGetMember(const Token& token) : ASTNode(NodeType::MEMBER_ACCESS, token) {}


  };

  class NodeStoreMember: public ASTNode
  {
    public:
      SmartASTNode obj_or_expr;
      SmartASTNode subscript_member_id;
      SmartASTNode expr_to_store;

      NodeStoreMember(const Token& token) : ASTNode(NodeType::MEMBER_STORE, token) {}

  };

  class NodeGetSubscript : public ASTNode
  {
    public:
      SmartASTNode obj_or_expr;
      SmartASTNode subscript_expr;

      NodeGetSubscript(const Token& token) : ASTNode(NodeType::GET_SUBSCRIPT, token) {}

  };

  class NodeStoreSubscript: public ASTNode
  {
    public:
      SmartASTNode obj_or_expr;
      SmartASTNode subscript_expr;
      SmartASTNode expr_to_store;

      NodeStoreSubscript(const Token& token) : ASTNode(NodeType::STORE_SUBSCRIPT, token) {}

  };

  // THIS IS CONSIDERED TO BE TOP-LEVEL BLOCK ON ITS OWN
  // I WILL INTRODUCE THE STATEMENT BLOCKS LATER ON
  // WHILE I AM REUSING THE SAME FUNCTION FOR PRINING OUT BLOCKS FOR PRINTING OUT WHILE BLOCK, THAT IS DONE PURELY FOR CONVINIENCE - THE TWO HAVE NOTHING TO DO WITH EACH OTHER AS WE ARE REUSING THE BODY MEMBER - NOT THE BLOCK ITSELF
  class NodeBlock : public ASTNode
  {
    public:
      SharedParamNode body;

      NodeBlock() : ASTNode(NodeType::BLOCK, Token()) {
        body = make_node<ListType>();
      }

      NodeBlock(const Token& token) : ASTNode(NodeType::BLOCK, token)
      {
        body = make_node<ListType>();
      }

      void push_back(SmartASTNode&& ast_node) {

        ListType* list = node_cast<ListType*>(body.get());

        list->push_back(
          std::move(ast_node)
        );

      }

      void set_body(SharedParamNode&& param_node) {
        body = std::move(param_node);
      }

      size_t block_size() {
        return node_cast<ListType*>(body.get())->size();
      }

      SmartASTNode& at(size_t i) { // SmartASTNode at(size_t) IS OK TOO DUE TO REFERENCE COUNTING BUT THE BENIFIT HERE IS THAT WE ARE NOT INCREMENTING THE REF COUNT
        return node_cast<ListType*>(body.get())->at(i);
      }

  };

  class NodeWhileBlock : public ASTNode
  {
    public:
      SmartASTNode condition;
      SharedParamNode body;

      NodeWhileBlock(const Token& token) : ASTNode(NodeType::WHILE_BLOCK, token)
      {
        body = make_node<ListType>();
      }

      void push_back(SmartASTNode&& ast_node) {

        ListType* list = node_cast<ListType*>(body.get());

        list->push_back(
          std::move(ast_node)
        );

      }

      void set_condition(SmartASTNode&& ast_node) {
        condition = std::move(ast_node);
      }

      void set_body(SharedParamNode&& param_node) {
        body = std::move(param_node);
      }

  };

  class NodeCatchBlock : public ASTNode
  {
    public:
      SmartASTNode catch_param_id; // NodeId
      SharedParamNode body;

      NodeCatchBlock(const Token& token) : ASTNode(NodeType::CATCH_BLOCK, token)
      {
        body = make_node<ListType>();
      }

      void push_back(SmartASTNode&& ast_node) {

        ListType* list = node_cast<ListType*>(body.get());

        list->push_back(
          std::move(ast_node)
        );

      }

      void set_catch_param_id(SmartASTNode&& ast_node) {
        catch_param_id = std::move(ast_node);
      }

      void set_body(SharedParamNode&& param_node) {
        body = std::move(param_node);
      }

  };

  class NodeTryCatchBlock : public ASTNode
  {
    public:
      SharedParamNode body;
      SmartASTNode catch_block;

      NodeTryCatchBlock(const Token& token) : ASTNode(NodeType::TRY_CATCH_BLOCK, token)
      {
        body = make_node<ListType>();
      }

      void push_back(SmartASTNode&& ast_node) {

        ListType* list = node_cast<ListType*>(body.get());

        list->push_back(
          std::move(ast_node)
        );

      }

      void set_catch_block(SmartASTNode&& ast_node) {
        catch_block = std::move(ast_node);
      }

      void set_body(SharedParamNode&& param_node) {
        body = std::move(param_node);
      }

  };

 class NodeConditionalSequence : public ASTNode
  {
    public:
      SharedParamNode body;

      NodeConditionalSequence(const Token& token) : ASTNode(NodeType::CONDITIONAL_SEQUENCE, token)
      {
        body = make_node<ListType>();
      }

      void push_back(SmartASTNode&& ast_node) {

        ListType* list = node_cast<ListType*>(body.get());

        list->push_back(
          std::move(ast_node)
        );

      }

      void set_body(SharedParamNode&& param_node) {
        body = std::move(param_node);
      }

      size_t block_size() {
        return node_cast<ListType*>(body.get())->size();
      }

      SmartASTNode& at(size_t i) { // SmartASTNode at(size_t) IS OK TOO DUE TO REFERENCE COUNTING BUT THE BENIFIT HERE IS THAT WE ARE NOT INCREMENTING THE REF COUNT
        return node_cast<ListType*>(body.get())->at(i);
      }

  };

  class NodeIfBlock : public ASTNode
  {
    public:
      SmartASTNode condition;
      SharedParamNode body;

      NodeIfBlock(const Token& token) : ASTNode(NodeType::IF_BLOCK, token)
      {
        body = make_node<ListType>();
      }

      void push_back(SmartASTNode&& ast_node) {

        ListType* list = node_cast<ListType*>(body.get());

        list->push_back(
          std::move(ast_node)
        );

      }

      void set_condition(SmartASTNode&& ast_node) {
        condition = std::move(ast_node);
      }

      void set_body(SharedParamNode&& param_node) {
        body = std::move(param_node);
      }

  };

  class NodeElseIfBlock : public ASTNode
  {
    public:
      SmartASTNode condition;
      SharedParamNode body;

      NodeElseIfBlock(const Token& token) : ASTNode(NodeType::ELSE_IF_BLOCK, token)
      {
        body = make_node<ListType>();
      }

      void push_back(SmartASTNode&& ast_node) {

        ListType* list = node_cast<ListType*>(body.get());

        list->push_back(
          std::move(ast_node)
        );

      }

      void set_condition(SmartASTNode&& ast_node) {
        condition = std::move(ast_node);
      }

      void set_body(SharedParamNode&& param_node) {
        body = std::move(param_node);
      }

  };

  class NodeElseBlock : public ASTNode
  {
    public:
      SharedParamNode body;

      NodeElseBlock(const Token& token) : ASTNode(NodeType::ELSE_BLOCK, token)
      {
        body = make_node<ListType>();
      }

      void push_back(SmartASTNode&& ast_node) {

        ListType* list = node_cast<ListType*>(body.get());

        list->push_back(
          std::move(ast_node)
        );

      }

      void set_body(SharedParamNode&& param_node) {
        body = std::move(param_node);
      }

  };

  class NodeFunction : public ASTNode
  {
    public:
      std::string function_name;
      SharedParamNode params;
      SharedParamNode body;
      size_t symbol_ref {0};

      NodeFunction(const Token& token) : ASTNode(NodeType::FUNCTION, token)
      {
        body = make_node<ListType>();
        params = make_node<ListType>();
      }

      void push_back(SmartASTNode&& ast_node) {

        ListType* list = node_cast<ListType*>(body.get());

        list->push_back(
          std::move(ast_node)
        );

      }

      void add_param(SmartASTNode&& ast_node) {
        (params.get())->push_back(
          std::move(ast_node)
        );
      }

      void set_body(SharedParamNode&& param_node) {
        body = std::move(param_node);
      }

      void set_function_name(const std::string& function_name) {
        this->function_name = function_name;
      }

      void set_symbol_ref(size_t symbol_ref) {
        this->symbol_ref = symbol_ref;
      }
  };


  class NodeContinue : public ASTNode
  {
    public:

      NodeContinue(const Token& token) : ASTNode(NodeType::CONTINUE, token)
      {
      }

  };

  class NodeBreak : public ASTNode
  {
    public:

      NodeBreak(const Token& token) : ASTNode(NodeType::BREAK, token)
      {
      }

  };

  class NodeReturn : public ASTNode
  {
    public:
      SmartASTNode expression;

      NodeReturn(const Token& token) : ASTNode(NodeType::RETURN, token)
      {
      }

      void set_expression(SmartASTNode&& ast_node) {
        this->expression = std::move(ast_node);
      }

  };

  class NodeThrow : public ASTNode
  {
    public:
      SmartASTNode expression;

      NodeThrow(const Token& token) : ASTNode(NodeType::THROW, token)
      {
      }

      void set_expression(SmartASTNode&& expr) {
        expression = std::move(expr);
      }

  };

  class NodeTrue : public ASTNode
  {
    public:

      NodeTrue(const Token& token) : ASTNode(NodeType::TRUE, token)
      {
      }

  };

  class NodeFalse : public ASTNode
  {
    public:

      NodeFalse(const Token& token) : ASTNode(NodeType::FALSE, token)
      {
      }

  };

  class NodeNull : public ASTNode
  {
    public:

      NodeNull(const Token& token) : ASTNode(NodeType::DECL_NULL, token)
      {
      }

  };

  class NodeDecl : public ASTNode
  {
    public:
      std::string decl_name;
      SmartASTNode expression;
      size_t symbol_ref {0};

      NodeDecl(const Token& token) : ASTNode(NodeType::DECL, token)
      {
      }

      void set_expression(SmartASTNode&& ast_node) {
        this->expression = std::move(ast_node);
      }

      void set_name(const std::string& decl_name) {
        this->decl_name = decl_name;
      }

      void set_symbol_ref(size_t symbol_ref) {
        this->symbol_ref = symbol_ref;
      }

  };

  class NodeExpressionComma : public ASTNode
  {

  public:
    SharedParamNode body;


    NodeExpressionComma(const Token& token) : ASTNode(NodeType::EXPRESSION_COMMA, token)
    {
        body = make_node<ListType>();
    }
  
    void push_back(SmartASTNode&& ast_node) {

        ListType* list = node_cast<ListType*>(body.get());

        list->push_back(
          std::move(ast_node)
        );

      }
  };

  class NodeTernary : public ASTNode
  {

  public:
    // Parameter Nodes is essentially supposed to represent a Binary Tree with left and right but it is more flexible as we can insert more than two nodes on one level
    // It also represents the function arguments from left-to-right for the given expression
    // SharedParamNode param_nodes;
    SmartASTNode condition;
    SmartASTNode left;
    SmartASTNode right;

    NodeTernary(const Token& token) : ASTNode(NodeType::TERNARY_CONDITIONAL, token)
    {
    }

    void insert_left(SmartASTNode && ast_node)
    {
      left = std::move(ast_node);
      // ListType* p_param_nodes = param_nodes.get();

      // TODO: Write a macro
      // p_param_nodes->push_front(ast_node);
    }

    void insert_right(SmartASTNode &&ast_node)
    {
      right = std::move(ast_node);
      /*
      ListType *p_param_nodes = param_nodes.get();

      p_param_nodes->push_back(ast_node);
      */
    }

    void set_condition(SmartASTNode&& ast_node) {
      condition = std::move(ast_node);
    }

  };


  class NodeLambdaExpression : public ASTNode
  {
    public:
      // ("lambda_" + (const void*) ptr) gives it uniqueness and doesn't conflict with the user-defined functions/variables
      // This is possible because the syntax of the language won't allow ".lambda_0x60726f1552d0"
      std::string name;

      size_t symbol_ref {0};

      SharedParamNode params;
      SharedParamNode body;

      SharedParamNode captured; // Captured/Closure Scope Variables


      NodeLambdaExpression(const Token& token) : ASTNode(NodeType::LAMBDA, token)
      {
        body = make_node<ListType>();
        params = make_node<ListType>();
        captured = make_node<ListType>();
      }

      void push_back(SmartASTNode&& ast_node) {

        ListType* list = node_cast<ListType*>(body.get());

        list->push_back(
          std::move(ast_node)
        );

      }

      void add_param(SmartASTNode&& ast_node) {
        (params.get())->push_back(
          std::move(ast_node)
        );
      }

      void set_body(SharedParamNode&& param_node) {
        body = std::move(param_node);
      }

      void add_captured(SmartASTNode&& ast_node) {

        assert(
          ast_node.get()->node_type == NodeType::CONST_ID
        );

        NodeId* node_id = node_cast<NodeId*>(ast_node.get());

        assert(
          node_id->symbol_ref != 0
        );

        if(is_captured(node_id->symbol_ref)) {
          return;
        }

        (captured.get())->push_back(
          std::move(ast_node)
        );
      }

      bool is_captured(size_t id_sym) {
        ListType* list = captured.get();

        for(size_t i = 0; i < list->size(); i++) {
          assert(list->at(i).get()->node_type == NodeType::CONST_ID);

          NodeId* node_id = node_cast<NodeId*>(list->at(i).get());

          assert(
            node_id->symbol_ref != 0
          );

          if(node_id->symbol_ref == id_sym) {
            return true;
          }
        }

        return false;
      }


  };

  class NodeHashTableExpression : public ASTNode
  {
    public:

      SharedParamNode keys;
      SharedParamNode values;

      NodeHashTableExpression(const Token& token) : ASTNode(NodeType::HashTableExpr, token)
      {
        keys = make_node<ListType>();
        values = make_node<ListType>();
      }

      void push_key(SmartASTNode&& key) {
        keys.get()->push_back(std::move(key));
      }

      void push_value(SmartASTNode&& value) {
        values.get()->push_back(std::move(value));
      }

  };

  class NodeArrayExpression : public ASTNode
  {
    public:

      SharedParamNode values;

      NodeArrayExpression(const Token& token) : ASTNode(NodeType::ArrayExpr, token)
      {
        values = make_node<ListType>();
      }

      void push_value(SmartASTNode&& value) {
        values.get()->push_back(std::move(value));
      }

  };

  class NodeParser
  {
  public:
    NodeParser() = default;


    std::string node_to_string(const SmartASTNode& node) {

      // Starting indent count for inner children is the (user-defined) indent level
      std::string result = _node_to_string(node.get(), indent_level);


      return result;

    }

    std::string node_ptr_to_string(ASTNode* node_ptr) {

      if(node_ptr == nullptr) {
        return "";
      }

      std::string result = _node_to_string(node_ptr, indent_level);

      return result;

    }

    // NOTE: Unsafe and it requires switch case NodeType as its own safety check. reinterpret_cast is OK in these cases where we hold the enum value type.
    // TODO: Consider turning this into a macro or (__attribute__(always_inline))

    template<class BlockType = NodeBlock*>
    std::string block_node_to_string(ASTNode* node_ptr, const size_t indent_count, const char* Block_Prefix = "Block") {
      BlockType node_block = node_cast<BlockType>(node_ptr);

      ListType *list = node_cast<ListType *>(node_block->body.get());

      std::string indent_string = repeat_string(" ", indent_count);

      std::string result = std::string(Block_Prefix) + "=[";

      size_t list_size = list->size();

      for (size_t i = 0; i < list_size; i++)
      {

        result += "\n" + indent_string;
        result += _node_to_string(list->at(i).get(), indent_count + indent_level);

        if (i < list_size - 1)
        {
          result += ",";
        }
      }

      if(list_size != 0) {
        // Closing backwards indent_count - indent_level
        result += "\n" + repeat_string(" ", indent_count - indent_level);
      }
      result += "]";

      return result;
    }

    std::string while_node_to_string(ASTNode* node_ptr, const size_t indent_count) {
      NodeWhileBlock* node_block = node_cast<NodeWhileBlock *>(node_ptr);

      std::string indent_string = repeat_string(" ", indent_count);

      std::string result = "WhileBlock=(";

      result += "\n" + indent_string;
      result += "Condition=(";
      result += _node_to_string(node_block->condition.get(), indent_count + indent_level);
      result += ")";

      result += "\n" + indent_string;

      // START: Format the Block
      result += block_node_to_string<NodeWhileBlock*>(node_block, indent_count + indent_level);
      // END: Format the Block


      // Enclose WhileBlock
      // Closing backwards indent_count - indent_level
      result += "\n" + repeat_string(" ", indent_count - indent_level);
      result += ")";

      return result;
    }

    std::string if_node_to_string(ASTNode* node_ptr, const size_t indent_count) {
      NodeIfBlock* node_block = node_cast<NodeIfBlock *>(node_ptr);

      std::string indent_string = repeat_string(" ", indent_count);

      std::string result = "IfBlock=(";

      result += "\n" + indent_string;
      result += "Condition=(";
      result += _node_to_string(node_block->condition.get(), indent_count + indent_level);
      result += ")";

      result += "\n" + indent_string;

      // START: Format the Block
      result += block_node_to_string<NodeIfBlock*>(node_block, indent_count + indent_level);
      // END: Format the Block


      // Enclose WhileBlock
      // Closing backwards indent_count - indent_level
      result += "\n" + repeat_string(" ", indent_count - indent_level);
      result += ")";

      return result;
    }

    std::string else_if_node_to_string(ASTNode* node_ptr, const size_t indent_count) {
      NodeElseIfBlock* node_block = node_cast<NodeElseIfBlock *>(node_ptr);

      std::string indent_string = repeat_string(" ", indent_count);

      std::string result = "ElseIfBlock=(";

      result += "\n" + indent_string;
      result += "Condition=(";
      result += _node_to_string(node_block->condition.get(), indent_count + indent_level);
      result += ")";

      result += "\n" + indent_string;

      // START: Format the Block
      result += block_node_to_string<NodeElseIfBlock*>(node_block, indent_count + indent_level);
      // END: Format the Block


      // Enclose WhileBlock
      // Closing backwards indent_count - indent_level
      result += "\n" + repeat_string(" ", indent_count - indent_level);
      result += ")";

      return result;
    }

    std::string else_node_to_string(ASTNode* node_ptr, const size_t indent_count) {
      NodeIfBlock* node_block = node_cast<NodeIfBlock *>(node_ptr);

      std::string indent_string = repeat_string(" ", indent_count);

      std::string result = "ElseBlock=(";

      result += "\n" + indent_string;

      // START: Format the Block
      result += block_node_to_string<NodeElseBlock*>(node_block, indent_count + indent_level);
      // END: Format the Block


      // Enclose WhileBlock
      // Closing backwards indent_count - indent_level
      result += "\n" + repeat_string(" ", indent_count - indent_level);
      result += ")";

      return result;
    }

    std::string try_catch_node_to_string(ASTNode* node_ptr, const size_t indent_count) {
      NodeTryCatchBlock* node_try_catch_block = node_cast<NodeTryCatchBlock *>(node_ptr);

      NodeCatchBlock* node_catch_block = node_cast<NodeCatchBlock *>(node_try_catch_block->catch_block.get());

      std::string indent_string = repeat_string(" ", indent_count);

      std::string result = "TryBlock=(";

      result += "\n" + indent_string;
      result += block_node_to_string<NodeTryCatchBlock*>(node_try_catch_block, indent_count + indent_level);


      result += ",\n" + indent_string;

      result += "CatchBlock=(";

      result += "\n" + repeat_string(" ", indent_count + indent_level);
      result += "CatchParam=(";
      result += _node_to_string(node_catch_block->catch_param_id.get(), indent_count + indent_level);
      result += "),";

      result += "\n" + repeat_string(" ", indent_count + indent_level);

      // std::cout << indent_count << std::endl;
      // std::cout << indent_level << std::endl;

      result += block_node_to_string<NodeCatchBlock*>(node_catch_block, indent_count + indent_level * 2);

      result += "\n" + indent_string + ")";

      /*

      result += "Condition=(";
      result += _node_to_string(node_block->condition.get(), indent_count + indent_level);
      result += ")";
      */



      // Enclose WhileBlock
      // Closing backwards indent_count - indent_level
      result += "\n" + repeat_string(" ", indent_count - indent_level);
      result += ")";

      return result;
    }

    std::string func_args_to_string(ListType* list, const size_t indent_count) {
      std::string indent_string = repeat_string(" ", indent_count);

      std::string args_result = "Args=(";

      size_t list_size = list->size();

      for (size_t i = 0; i < list_size; i++)
      {

        args_result += "\n" + indent_string;
        args_result += _node_to_string(list->at(i).get(), indent_count + indent_level);

        if (i < list_size - 1)
        {
          args_result += ",";
        }
      }

      if(list_size != 0) {
        // Closing backwards indent_count - indent_level
        args_result += "\n" + repeat_string(" ", indent_count - indent_level);
      }

      args_result += ")";

      return args_result;
    }

    std::string list_to_string(ListType* list, const size_t indent_count, const char* LIST_NAME) {
      std::string indent_string = repeat_string(" ", indent_count);

      std::string args_result = std::string(LIST_NAME) + "=(";

      size_t list_size = list->size();

      for (size_t i = 0; i < list_size; i++)
      {

        args_result += "\n" + indent_string;
        args_result += _node_to_string(list->at(i).get(), indent_count + indent_level);

        if (i < list_size - 1)
        {
          args_result += ",";
        }
      }

      if(list_size != 0) {
        // Closing backwards indent_count - indent_level
        args_result += "\n" + repeat_string(" ", indent_count - indent_level);
      }

      args_result += ")";

      return args_result;
    }

    std::string func_node_to_string(ASTNode* node_ptr, const size_t indent_count) {
      NodeFunction* node_func = node_cast<NodeFunction *>(node_ptr);

      std::string indent_string = repeat_string(" ", indent_count);

      std::string result = "FuncDef=(";
      result += "\n" + indent_string;
      result += "Name=\"" + node_func->function_name + '"';

      result += ",\n" + indent_string;
      // START: Format the Function Parameters
      ListType *list = node_cast<ListType *>(node_func->params.get());
      result += list_to_string(list, indent_count + indent_level, "Params");
      // END: Format the Function Parameters
      result += ",\n" + indent_string;

      result += block_node_to_string<NodeFunction*>(node_func, indent_count + indent_level, "Body");


      // Enclose FuncCall
      // Closing backwards indent_count - indent_level
      result += "\n" + repeat_string(" ", indent_count - indent_level);
      result += ")";

      // NOTE: SINCE WE ARE NOT EXACTLY UNIT TESTING THE NodeId symbol ref, IT IS SUITABLE THAT WE PUT IT HERE WE DISPLAY ALL THE NODES BEFORE WE UNIT-TEST/COMPARE THEIR AST CONTENT 
      assert(
        node_func->symbol_ref != 0
      );

      return result;
    }

    std::string func_call_node_to_string(ASTNode* node_ptr, const size_t indent_count) {
      NodeFuncCall* node_func_call = node_cast<NodeFuncCall *>(node_ptr);

      std::string indent_string = repeat_string(" ", indent_count);

      std::string result = "FuncCall=(";

      result += "\n" + indent_string;
      result += "Callee=(";
      result += _node_to_string(node_func_call->callee.get(), indent_count + indent_level);
      result += ")";

      result += "\n" + indent_string;

      // START: Format the Function Arguments
      ListType *list = node_cast<ListType *>(node_func_call->args.get());
      result += func_args_to_string(list, indent_count + indent_level);
      // END: Format the Function Arguments


      // Enclose FuncCall
      // Closing backwards indent_count - indent_level
      result += "\n" + repeat_string(" ", indent_count - indent_level);
      result += ")";

      return result;
    }

    std::string lambda_node_to_string(ASTNode* node_ptr, const size_t indent_count) {
      NodeLambdaExpression* node_func = node_cast<NodeLambdaExpression *>(node_ptr);

      std::string indent_string = repeat_string(" ", indent_count);

      std::string result = "LambdaExpression=(";
      result += "\n" + indent_string;

      ListType* captured_list = node_cast<ListType *>(node_func->captured.get());

      result += list_to_string(captured_list, indent_count + indent_level, "Captured");

      result += ",\n" + indent_string;
      // START: Format the Function Parameters
      ListType *list = node_cast<ListType *>(node_func->params.get());
      result += list_to_string(list, indent_count + indent_level, "Params");
      // END: Format the Function Parameters
      result += ",\n" + indent_string;

      result += block_node_to_string<NodeLambdaExpression*>(node_func, indent_count + indent_level, "Body");


      // Enclose FuncCall
      // Closing backwards indent_count - indent_level
      result += "\n" + repeat_string(" ", indent_count - indent_level);
      result += ")";

      return result;
    }

    std::string _node_to_string(ASTNode* node_ptr, const size_t indent_count)
    {
      std::string result;

      // ASTNode *node_ptr = node.get();

      NodeType node_type = node_ptr->node_type;

      switch (node_type)
      {
      case NodeType::BLOCK:
      {
        return block_node_to_string(node_ptr, indent_count);
      }
      case NodeType::WHILE_BLOCK:
      {
        return while_node_to_string(node_ptr, indent_count);
      }
      case NodeType::IF_BLOCK: {
        return if_node_to_string(node_ptr, indent_count);
      }
      case NodeType::ELSE_IF_BLOCK: {
        return else_if_node_to_string(node_ptr, indent_count);
      }
      case NodeType::ELSE_BLOCK: {
        return else_node_to_string(node_ptr, indent_count);
      }
      case NodeType::CALL_FUNC:
      {
        return func_call_node_to_string(node_ptr, indent_count);
      }
      case NodeType::TRY_CATCH_BLOCK: {
        return try_catch_node_to_string(node_ptr, indent_count);
      }
      case NodeType::FUNCTION: {
        return func_node_to_string(node_ptr, indent_count);
      }
      case NodeType::LAMBDA: {
        return lambda_node_to_string(node_ptr, indent_count);
      }

      case NodeType::CONST_ID:
      {
        NodeId *node_id = node_cast<NodeId *>(node_ptr);
        
        std::string ID_result = "Id(";
        ID_result += "value=";
        ID_result += '"' + node_id->token.get_val() + '"';
        ID_result += ")";


        // NOTE: SINCE WE ARE NOT EXACTLY UNIT TESTING THE NodeId symbol ref, IT IS SUITABLE THAT WE PUT IT HERE WE DISPLAY ALL THE NODES BEFORE WE UNIT-TEST/COMPARE THEIR AST CONTENT 
        assert(
          node_id->symbol_ref != 0
        );

        result += ID_result;

        break;
      }
      case NodeType::CONST_NUM:
      {
        NodeNum *node_num = node_cast<NodeNum *>(node_ptr);

        // NOTE: WE ARE NOT UNIT TESTING WHETHER THE NUM_VAL IS ASSIGNED LIKE WE DO FOR SYM_REF DUE TO SOME DOUBLE 1.0000 problems and such. We are better off just displaying the token-verified number as a tokenized string
        // THIS UNIT TESTING TAKES PLACE IN ASTVIRTUALMACHINE
        std::string NUM_result = "Num(";
        NUM_result += "value=";
        NUM_result += '"' + node_num->token.get_val() + '"';
        NUM_result += ")";

        result += NUM_result;

        break;
      }
      case NodeType::CONST_STRING:
      {
        NodeString *node_str = node_cast<NodeString *>(node_ptr);

        // NOTE: WE ARE NOT UNIT TESTING WHETHER THE NUM_VAL IS ASSIGNED LIKE WE DO FOR SYM_REF DUE TO SOME DOUBLE 1.0000 problems and such. We are better off just displaying the token-verified number as a tokenized string
        // THIS UNIT TESTING TAKES PLACE IN ASTVIRTUALMACHINE
        std::string STR_result = "String(";
        STR_result += "value=";

        // STR_result += '"' + node_str->str_val + '"';
        STR_result += escaped(node_str->str_val);
        STR_result += ")";

        result += STR_result;

        break;
      }
      case NodeType::OP_ADDITIVE:
      {
        NodeAdditive *node_additive = node_cast<NodeAdditive *>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string ADD_result = "Add(";

        ADD_result += "\n" + indent_string;
        ADD_result += "left=";
        ADD_result += _node_to_string(node_additive->left.get(), indent_count + indent_level);

        ADD_result += ", \n" + indent_string;
        ADD_result += "right=";
        ADD_result += _node_to_string(node_additive->right.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        ADD_result += "\n" + repeat_string(" ", indent_count - indent_level);
        ADD_result += ")";

        result += ADD_result;

        break;
      }
      case NodeType::OP_SUBTRACT:
      {
        NodeSubtract *node_subtract = node_cast<NodeSubtract *>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string SUBTRACT_result = "Subtract(";

        SUBTRACT_result += "\n" + indent_string;
        SUBTRACT_result += "left=";
        SUBTRACT_result += _node_to_string(node_subtract->left.get(), indent_count + indent_level);

        SUBTRACT_result += ", \n" + indent_string;
        SUBTRACT_result += "right=";
        SUBTRACT_result += _node_to_string(node_subtract->right.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        SUBTRACT_result += "\n" + repeat_string(" ", indent_count - indent_level);
        SUBTRACT_result += ")";

        result += SUBTRACT_result;

        break;
      }
      case NodeType::OP_MULTIPLY:
      {
        NodeMultiply *node_multiply = node_cast<NodeMultiply *>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string MULTIPLY_result = "Multiply(";

        MULTIPLY_result += "\n" + indent_string;
        MULTIPLY_result += "left=";
        MULTIPLY_result += _node_to_string(node_multiply->left.get(), indent_count + indent_level);

        MULTIPLY_result += ", \n" + indent_string;
        MULTIPLY_result += "right=";
        MULTIPLY_result += _node_to_string(node_multiply->right.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        MULTIPLY_result += "\n" + repeat_string(" ", indent_count - indent_level);
        MULTIPLY_result += ")";

        result += MULTIPLY_result;

        break;
      }
      case NodeType::OP_DIVIDE:
      {
        NodeDivide *node_divide = node_cast<NodeDivide *>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string DIV_result = "Divide(";

        DIV_result += "\n" + indent_string;
        DIV_result += "left=";
        DIV_result += _node_to_string(node_divide->left.get(), indent_count + indent_level);

        DIV_result += ", \n" + indent_string;
        DIV_result += "right=";
        DIV_result += _node_to_string(node_divide->right.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        DIV_result += "\n" + repeat_string(" ", indent_count - indent_level);
        DIV_result += ")";

        result += DIV_result;

        break;
      }
      case NodeType::OP_LESS_THAN:
      {
        NodeLessThan *node_less_than = node_cast<NodeLessThan *>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string LESS_THAN_result = "RelationalLessThan(";

        LESS_THAN_result += "\n" + indent_string;
        LESS_THAN_result += "left=";
        LESS_THAN_result += _node_to_string(node_less_than->left.get(), indent_count + indent_level);

        LESS_THAN_result += ", \n" + indent_string;
        LESS_THAN_result += "right=";
        LESS_THAN_result += _node_to_string(node_less_than->right.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        LESS_THAN_result += "\n" + repeat_string(" ", indent_count - indent_level);
        LESS_THAN_result += ")";

        result += LESS_THAN_result;

        break;
      }
      case NodeType::OP_GREATER_THAN:
      {
        NodeGreaterThan *node_greater_than = node_cast<NodeGreaterThan* >(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string GREATER_THAN_result = "RelationalGreaterThan(";

        GREATER_THAN_result += "\n" + indent_string;
        GREATER_THAN_result += "left=";
        GREATER_THAN_result += _node_to_string(node_greater_than->left.get(), indent_count + indent_level);

        GREATER_THAN_result += ", \n" + indent_string;
        GREATER_THAN_result += "right=";
        GREATER_THAN_result += _node_to_string(node_greater_than->right.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        GREATER_THAN_result += "\n" + repeat_string(" ", indent_count - indent_level);
        GREATER_THAN_result += ")";

        result += GREATER_THAN_result;

        break;
      }
      case NodeType::OP_GREATER_THAN_EQUAL_TO:
      {
        NodeGreaterThanEqualTo *node_greater_than_equal_to = node_cast<NodeGreaterThanEqualTo *>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string GREATER_THAN_EQUAL_TO_result = "RelationalGreaterThanEqualTo(";

        GREATER_THAN_EQUAL_TO_result += "\n" + indent_string;
        GREATER_THAN_EQUAL_TO_result += "left=";
        GREATER_THAN_EQUAL_TO_result += _node_to_string(node_greater_than_equal_to->left.get(), indent_count + indent_level);

        GREATER_THAN_EQUAL_TO_result += ", \n" + indent_string;
        GREATER_THAN_EQUAL_TO_result += "right=";
        GREATER_THAN_EQUAL_TO_result += _node_to_string(node_greater_than_equal_to->right.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        GREATER_THAN_EQUAL_TO_result += "\n" + repeat_string(" ", indent_count - indent_level);
        GREATER_THAN_EQUAL_TO_result += ")";

        result += GREATER_THAN_EQUAL_TO_result;

        break;
      }
      case NodeType::OP_LESS_THAN_EQUAL_TO:
      {
        NodeLessThanEqualTo *node_less_than_equal_to = node_cast<NodeLessThanEqualTo *>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string LESS_THAN_EQUAL_TO_result = "RelationalLessThanEqualTo(";

        LESS_THAN_EQUAL_TO_result += "\n" + indent_string;
        LESS_THAN_EQUAL_TO_result += "left=";
        LESS_THAN_EQUAL_TO_result += _node_to_string(node_less_than_equal_to->left.get(), indent_count + indent_level);

        LESS_THAN_EQUAL_TO_result += ", \n" + indent_string;
        LESS_THAN_EQUAL_TO_result += "right=";
        LESS_THAN_EQUAL_TO_result += _node_to_string(node_less_than_equal_to->right.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        LESS_THAN_EQUAL_TO_result += "\n" + repeat_string(" ", indent_count - indent_level);
        LESS_THAN_EQUAL_TO_result += ")";

        result += LESS_THAN_EQUAL_TO_result;

        break;
      }
      case NodeType::OP_EQUAL_TO:
      {
        NodeEqualTo *node_equal = node_cast<NodeEqualTo *>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string EQUAL_result = "RelationalEqualTo(";

        EQUAL_result += "\n" + indent_string;
        EQUAL_result += "left=";
        EQUAL_result += _node_to_string(node_equal->left.get(), indent_count + indent_level);

        EQUAL_result += ", \n" + indent_string;
        EQUAL_result += "right=";
        EQUAL_result += _node_to_string(node_equal->right.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        EQUAL_result += "\n" + repeat_string(" ", indent_count - indent_level);
        EQUAL_result += ")";

        result += EQUAL_result;

        break;
      }
      case NodeType::OP_NOT_EQUAL_TO:
      {
        NodeNotEqualTo *node_not_equal = node_cast<NodeNotEqualTo *>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string NOT_EQUAL_result = "RelationalNotEqualTo(";

        NOT_EQUAL_result += "\n" + indent_string;
        NOT_EQUAL_result += "left=";
        NOT_EQUAL_result += _node_to_string(node_not_equal->left.get(), indent_count + indent_level);

        NOT_EQUAL_result += ", \n" + indent_string;
        NOT_EQUAL_result += "right=";
        NOT_EQUAL_result += _node_to_string(node_not_equal->right.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        NOT_EQUAL_result += "\n" + repeat_string(" ", indent_count - indent_level);
        NOT_EQUAL_result += ")";

        result += NOT_EQUAL_result;

        break;
      }
      case NodeType::OP_LOGICAL_AND:
      {
        NodeLogicalAnd *node_logical_and = node_cast<NodeLogicalAnd *>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string LOGICAL_AND_result = "LogicalAnd(";

        LOGICAL_AND_result += "\n" + indent_string;
        LOGICAL_AND_result += "left=";
        LOGICAL_AND_result += _node_to_string(node_logical_and->left.get(), indent_count + indent_level);

        LOGICAL_AND_result += ", \n" + indent_string;
        LOGICAL_AND_result += "right=";
        LOGICAL_AND_result += _node_to_string(node_logical_and->right.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        LOGICAL_AND_result += "\n" + repeat_string(" ", indent_count - indent_level);
        LOGICAL_AND_result += ")";

        result += LOGICAL_AND_result;

        break;
      }
      case NodeType::OP_LOGICAL_OR:
      {
        NodeLogicalOr *node_logical_or = node_cast<NodeLogicalOr *>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string LOGICAL_OR_result = "LogicalOr(";

        LOGICAL_OR_result += "\n" + indent_string;
        LOGICAL_OR_result += "left=";
        LOGICAL_OR_result += _node_to_string(node_logical_or->left.get(), indent_count + indent_level);

        LOGICAL_OR_result += ", \n" + indent_string;
        LOGICAL_OR_result += "right=";
        LOGICAL_OR_result += _node_to_string(node_logical_or->right.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        LOGICAL_OR_result += "\n" + repeat_string(" ", indent_count - indent_level);
        LOGICAL_OR_result += ")";

        result += LOGICAL_OR_result;

        break;
      }
      case NodeType::OP_ASSIGNMENT:
      {
        NodeAssignment *node_assignment = node_cast<NodeAssignment*>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string ASSIGNMENT_result = "AssignmentExpression(";

        ASSIGNMENT_result += "\n" + indent_string;
        ASSIGNMENT_result += "left=";
        ASSIGNMENT_result += _node_to_string(node_assignment->left.get(), indent_count + indent_level);

        ASSIGNMENT_result += ", \n" + indent_string;
        ASSIGNMENT_result += "right=";
        ASSIGNMENT_result += _node_to_string(node_assignment->right.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        ASSIGNMENT_result += "\n" + repeat_string(" ", indent_count - indent_level);
        ASSIGNMENT_result += ")";

        result += ASSIGNMENT_result;

        break;
      }
      case NodeType::SUM_ASSIGNMENT:
      {
        NodeSumAssignment *node_assignment = node_cast<NodeSumAssignment*>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string ASSIGNMENT_result = "SumAssignmentExpression(";

        ASSIGNMENT_result += "\n" + indent_string;
        ASSIGNMENT_result += "left=";
        ASSIGNMENT_result += _node_to_string(node_assignment->left.get(), indent_count + indent_level);

        ASSIGNMENT_result += ", \n" + indent_string;
        ASSIGNMENT_result += "right=";
        ASSIGNMENT_result += _node_to_string(node_assignment->right.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        ASSIGNMENT_result += "\n" + repeat_string(" ", indent_count - indent_level);
        ASSIGNMENT_result += ")";

        result += ASSIGNMENT_result;

        break;
      }
      case NodeType::OP_LOGICAL_NOT:
      {
        NodeLogicalNot *node_logical_not = node_cast<NodeLogicalNot*>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string LOGICAL_NOT_result = "LogicalNot(";

        LOGICAL_NOT_result += "\n" + indent_string;
        LOGICAL_NOT_result += "expr=";
        LOGICAL_NOT_result += _node_to_string(node_logical_not->expression.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        LOGICAL_NOT_result += "\n" + repeat_string(" ", indent_count - indent_level);
        LOGICAL_NOT_result += ")";

        result += LOGICAL_NOT_result;

        break;
      }
      case NodeType::OP_UNARY_MINUS:
      {
        NodeUnaryMinus *node_unary_minus = node_cast<NodeUnaryMinus*>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string UNARY_MINUS_result = "UnaryMinus(";

        UNARY_MINUS_result += "\n" + indent_string;
        UNARY_MINUS_result += "expr=";
        UNARY_MINUS_result += _node_to_string(node_unary_minus->expression.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        UNARY_MINUS_result += "\n" + repeat_string(" ", indent_count - indent_level);
        UNARY_MINUS_result += ")";

        result += UNARY_MINUS_result;

        break;
      }
      case NodeType::OP_UNARY_PLUS:
      {
        NodeUnaryPlus *node_unary_plus = node_cast<NodeUnaryPlus*>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string UNARY_PLUS_result = "UnaryPlus(";

        UNARY_PLUS_result += "\n" + indent_string;
        UNARY_PLUS_result += "expr=";
        UNARY_PLUS_result += _node_to_string(node_unary_plus->expression.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        UNARY_PLUS_result += "\n" + repeat_string(" ", indent_count - indent_level);
        UNARY_PLUS_result += ")";

        result += UNARY_PLUS_result;

        break;
      }
      case NodeType::BREAK: {
        result += "Break()";
        break;
      }
      case NodeType::CONTINUE: {
        result += "Continue()";
        break;
      }
      case NodeType::TRUE: {
        result += "True()";
        break;
      }
      case NodeType::FALSE: {
        result += "False()";
        break;
      }
      case NodeType::DECL_NULL: {
        result += "Null()";
        break;
      }

      case NodeType::THROW: {
        NodeThrow *node_throw = node_cast<NodeThrow*>(node_ptr);
        result += "Throw(" + _node_to_string(node_throw->expression.get(), indent_count) + ")";
        break;
      }
      case NodeType::RETURN:
      {
        NodeReturn *node_return = node_cast<NodeReturn *>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string RETURN_result = "Return(";

        RETURN_result += "\n" + indent_string;
        RETURN_result += "expr=";
        RETURN_result += _node_to_string(node_return->expression.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        RETURN_result += "\n" + repeat_string(" ", indent_count - indent_level);
        RETURN_result += ")";

        result += RETURN_result;

        break;
      }
      case NodeType::DECL: {
        NodeDecl *node_decl = node_cast<NodeDecl *>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string DECL_result = "Decl(";

        DECL_result += "\n" + indent_string;
        DECL_result += "Name=\"" + node_decl->decl_name + '"';

        DECL_result += ",\n" + indent_string;
        DECL_result += "Init=";
        DECL_result += _node_to_string(node_decl->expression.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        DECL_result += "\n" + repeat_string(" ", indent_count - indent_level);
        DECL_result += ")";
      
        // NOTE: SINCE WE ARE NOT EXACTLY UNIT TESTING THE NodeId symbol ref, IT IS SUITABLE THAT WE PUT IT HERE WE DISPLAY ALL THE NODES BEFORE WE UNIT-TEST/COMPARE THEIR AST CONTENT 
        // HOWEVER, THIS COULD CAUSE ISSUES FOR FAILING TESTS IF WE BUILD THE NODE IN SOME CASES NOT SET THE SYMBOL
        assert(
          node_decl->symbol_ref != 0
        );

        result += DECL_result;

        break;
      }
      case NodeType::MEMBER_ACCESS: {
        NodeGetMember *node_member = node_cast<NodeGetMember*>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string MEMBER_result = "GetMember(";

        MEMBER_result += "\n" + indent_string;
        MEMBER_result += "obj_or_expr=";
        MEMBER_result += _node_to_string(node_member->obj_or_expr.get(), indent_count + indent_level);

        MEMBER_result += ", \n" + indent_string;
        MEMBER_result += "member_id=";
        MEMBER_result += _node_to_string(node_member->member_identifier.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        MEMBER_result += "\n" + repeat_string(" ", indent_count - indent_level);
        MEMBER_result += ")";

        /*
        // NOTE: node_member->member_identifier is NodeId already. Meaning we already perform/apply this check
        assert(
          node_member->symbol_ref != 0
        );
        */

        result += MEMBER_result;

        break;
      }
      case NodeType::MEMBER_STORE: {
        NodeStoreMember *node_store_member = node_cast<NodeStoreMember*>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string MEMBER_result = "StoreMember(";

        MEMBER_result += "\n" + indent_string;
        MEMBER_result += "obj_or_expr=";
        MEMBER_result += _node_to_string(node_store_member->obj_or_expr.get(), indent_count + indent_level);

        MEMBER_result += ", \n" + indent_string;
        MEMBER_result += "subscript_member_id=";
        MEMBER_result += _node_to_string(node_store_member->subscript_member_id.get(), indent_count + indent_level);

        MEMBER_result += ", \n" + indent_string;
        MEMBER_result += "expr_to_store=";
        MEMBER_result += _node_to_string(node_store_member->expr_to_store.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        MEMBER_result += "\n" + repeat_string(" ", indent_count - indent_level);
        MEMBER_result += ")";

        /*
        // NOTE: node_member->member_identifier is NodeId already. Meaning we already perform/apply this check
        assert(
          node_member->symbol_ref != 0
        );
        */

        result += MEMBER_result;

        break;
      }

      case NodeType::GET_SUBSCRIPT: {
        NodeGetSubscript* node_subscript = node_cast<NodeGetSubscript*>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string SUBSCRIPT_result = "GetSubscript(";

        SUBSCRIPT_result += "\n" + indent_string;
        SUBSCRIPT_result += "obj_or_expr=";
        SUBSCRIPT_result += _node_to_string(node_subscript->obj_or_expr.get(), indent_count + indent_level);

        SUBSCRIPT_result += ", \n" + indent_string;
        SUBSCRIPT_result += "subscript_expr=";
        SUBSCRIPT_result += _node_to_string(node_subscript->subscript_expr.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        SUBSCRIPT_result += "\n" + repeat_string(" ", indent_count - indent_level);
        SUBSCRIPT_result += ")";

        /*
        // NOTE: node_member->member_identifier is NodeId already. Meaning we already perform/apply this check
        assert(
          node_member->symbol_ref != 0
        );
        */

        result += SUBSCRIPT_result;

        break;
      }

      case NodeType::STORE_SUBSCRIPT: {
        NodeStoreSubscript* node_store_member = node_cast<NodeStoreSubscript*>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string MEMBER_result = "StoreSubscript(";

        MEMBER_result += "\n" + indent_string;
        MEMBER_result += "obj_or_expr=";
        MEMBER_result += _node_to_string(node_store_member->obj_or_expr.get(), indent_count + indent_level);

        MEMBER_result += ", \n" + indent_string;
        MEMBER_result += "subscript_expr=";
        MEMBER_result += _node_to_string(node_store_member->subscript_expr.get(), indent_count + indent_level);

        MEMBER_result += ", \n" + indent_string;
        MEMBER_result += "expr_to_store=";
        MEMBER_result += _node_to_string(node_store_member->expr_to_store.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        MEMBER_result += "\n" + repeat_string(" ", indent_count - indent_level);
        MEMBER_result += ")";

        /*
        // NOTE: node_member->member_identifier is NodeId already. Meaning we already perform/apply this check
        assert(
          node_member->symbol_ref != 0
        );
        */

        result += MEMBER_result;

        break;
      }

      case NodeType::CONDITIONAL_SEQUENCE: {

        NodeConditionalSequence* node_block = node_cast<NodeConditionalSequence*>(node_ptr);

        std::string block_result;

        block_result += block_node_to_string<NodeConditionalSequence*>(node_block, indent_count, "ConditionalSequence");
        
        result += block_result;

        break;
      }

      case NodeType::EXPRESSION_COMMA:
      {
        NodeExpressionComma* node_block = node_cast<NodeExpressionComma*>(node_ptr);

        std::string block_result;

        block_result += block_node_to_string<NodeExpressionComma*>(node_block, indent_count, "ExpressionComma");
        
        result += block_result;

        break;
      }
      case NodeType::TERNARY_CONDITIONAL:
      {
        NodeTernary *node_ternary = node_cast<NodeTernary *>(node_ptr);

        std::string indent_string = repeat_string(" ", indent_count);

        std::string _result = "TernaryExpression(";

        _result += "\n" + indent_string;
        _result += "condition=";
        _result += _node_to_string(node_ternary->condition.get(), indent_count + indent_level);

        _result += ", \n" + indent_string;
        _result += "left=";
        _result += _node_to_string(node_ternary->left.get(), indent_count + indent_level);

        _result += ", \n" + indent_string;
        _result += "right=";
        _result += _node_to_string(node_ternary->right.get(), indent_count + indent_level);

        // Closing backwards indent_count - indent_level
        _result += "\n" + repeat_string(" ", indent_count - indent_level);
        _result += ")";

        result += _result;

        break;
      }

      case NodeType::HashTableExpr:
      {
        NodeHashTableExpression* node_expr = node_cast<NodeHashTableExpression*>(node_ptr);

        std::string _result = "HashTableExpr(";

        std::string indent_string = repeat_string(" ", indent_count);


        assert(
          node_expr->keys.get()->size() == node_expr->values.get()->size()
        );

        _result += "\n" + indent_string;

        _result += list_to_string(
          node_expr->keys.get(),
          indent_count + indent_level,
          "Keys"
        );
        _result += ", \n" + indent_string;


        _result += list_to_string(
          node_expr->values.get(),
          indent_count + indent_level,
          "Values"
        );

        result += _result;

        break;
      }

      case NodeType::ArrayExpr:
      {
        NodeArrayExpression* node_expr = node_cast<NodeArrayExpression*>(node_ptr);

        std::string _result = "ArrayExpr(";

        std::string indent_string = repeat_string(" ", indent_count);


        _result += "\n" + indent_string;

        _result += list_to_string(
          node_expr->values.get(),
          indent_count + indent_level,
          "Values"
        );


        result += _result;

        break;
      }

      default:
      {
        result += "Node(Invalid)";
        break;
      }

      }

      return result;
    }

    private:
      size_t indent_level{2}; // by 2
  };

  // TODO: Move inside of the class somehow

  using LexAnalysis::Lexer;

  using TokenGroup = LexAnalysis::TokenGroup;


  class SyntaxError {
    public:
      std::string err_message;

      SyntaxError() = default;

      SyntaxError(const std::string& err_message) : err_message{err_message} {}
      SyntaxError(std::string &&err_message) : err_message{std::move(err_message)} {}

      const std::string& get_error() const {
        return err_message; // NOTE: Avoiding the copy (constructor) here by having the const ref in the function return signature. NOTE THAT THIS IS NOT COPY ELISION AS WE ARE NOT RETURNING THE VARIABLE LOCAL TO THE FUNCTION SCOPE - THIS IS this->err_messagr in other words
      }

  };

  enum class BlockType {
    TOP_LEVEL,
    FUNC,
    WHILE,
    TRY,
    CATCH,
    LAMBDA,
    IF,
    ELSE_IF,
    ELSE,

    INVALID,
  };

  class BlockFrame {
    public:
      std::unordered_map<size_t, size_t> scope;

      BlockType block_type {BlockType::INVALID};
      ASTNode* node {nullptr};

      // Variable Slot for the current frame
      size_t var_scope_inx  {0};


      BlockFrame() = default;
      

      BlockFrame(BlockType blocktype) : block_type {blocktype} {}

      BlockFrame(BlockType blocktype, ASTNode* node) : block_type {blocktype}, node{node} {}

      void insert_var(size_t sym_ref) {
        auto it = scope.find(sym_ref);

        if(it == scope.end()) {
          scope.insert({ sym_ref, var_scope_inx++ });
        }

      }

      bool is_var_defined(size_t sym_ref) {
        auto it = scope.find(sym_ref);

        if(it != scope.end()) {
          return true;
        }

        return false;
      }


  };

  class AstGenerator
  {

  private:
    Lexer lexer;
    std::vector<SyntaxError> error_queue;
    /// TODO: Include the full directory path to the file
    std::string file_name = "main.dcl";
    Context* context { nullptr };

  public:

    std::vector<BlockFrame> block_stack;

    AstGenerator() = default;


    static SmartASTNode generateNode(const std::string& source_code, Context* context) {
      AstGenerator ast_generator;
      NodeParser node_parser;

      ast_generator.set_source(source_code.c_str());

      ast_generator.attach_context(context);

      SmartASTNode ast_root = ast_generator.parse();

      const auto& errors = ast_generator.get_syntax_errors();

      assert(errors.size() == 0);

      return ast_root;

    }

    const std::vector<SyntaxError>& get_syntax_errors() const {
      return error_queue;
    }

    void attach_context(Context* context) {
      this->context = context;
    }

    void set_source(const char* source) {
      lexer.set_stream(Lexer::Stream(source));
    }

    SmartASTNode parse() {
      assert(context != nullptr);


      BlockFrame top_level_frame = BlockFrame(BlockType::TOP_LEVEL);

      Context::BuiltIns& builtins = context->builtins;
      // Treat builtin variables as global variables for fast lookup that gets around the name resolution performance handicap
      for(auto start = builtins.scope.begin(); start != builtins.scope.end(); start++) {
        size_t global_builtin_sym = start->first;

        top_level_frame.insert_var(global_builtin_sym);
      }


      block_stack.push_back(
        std::move(top_level_frame)
      );


      SmartASTNode node = parse_block(false);

      block_stack.pop_back();

      return node;
    }

    SmartASTNode parse_block(bool nested)
    {
      SmartASTNode block_node = make_node<NodeBlock>();

      NodeBlock* raw_block_node = node_cast<NodeBlock*>(block_node.get());


      while (!lexer.is_over())
      {

        Lexer::Peekable peek_block_token = lexer.peek_token(TokenGroup::SYMBOL);

        // Note: Only a nested block can return '}'
        if(nested && peek_block_token.get_type() == TokenType::SYM_CLOSE_B) {
          return block_node;
        }
        // Ignoring the semicolon ';'
        else if (peek_block_token.get_type() == TokenType::SEMI_COLON) {
          lexer.eat_peekable(peek_block_token);
          lexer.skip_whitespace();
          continue;
        } else if(peek_block_token.get_type() == TokenType::NULL_CHAR) {
          // NOTE: This is needed for "while(1) {    " or "     " cases so we must make sure NOT to parse null terminated tokens
          // Once the loop continues, (!lexer.is_over()) above evaluates to false
          lexer.eat_peekable(peek_block_token);
          continue;
        }

        Lexer::Peekable keyword_token = lexer.peek_token(TokenGroup::KEYWORD);


        if(keyword_token.get_type() == TokenType::KEYWORD_BREAK) {
          lexer.eat_peekable(keyword_token);

          SmartASTNode node_break = make_node<NodeBreak>(keyword_token.token);

          raw_block_node->push_back(std::move(node_break));

          // Back trace the block stack until the first control-flow (while, for) wins!
          // NOTE: Same logic applied for the continue keyword

          bool control_flow_loop_found = false;


          // for(size_t i = block_stack.size() - 1; i >= 0; i--) { // PLEASE NEVER USE the size_t in this loop like this
          for(size_t i = block_stack.size(); i > 0; i--) {
            BlockFrame& block_frame = block_stack[i - 1];
            // The first loop statement found in the outer block wins! Same logic is applied for the continue keyword
            if(block_frame.block_type == BlockType::WHILE) {
              control_flow_loop_found = true;
              break;
            }
            // Lambda is a hard stop :)
            else if(block_frame.block_type == BlockType::LAMBDA) {
              break;
            }
            // TODO: else if(block_frame.block_type == BlockType::STATEMENT_BLOCK) SHOULD BE HARD STOP
            // However, definitely not. This should work:
            /*
              decl i = 0
              while(i < 10) {
                {
                  break;
                }
                i = i + 1
              }

              assert(i == 0)
            */
          }


          if(!control_flow_loop_found) {
            error_queue.push_back(
              SyntaxError("No matching loop for the break at ...") // TODO: Improve the error message, of course
            );
          }
          {
              // START: END OF LINE REQUIREMENT
              lexer.skip_whitespace_except_newline();

              char current_char = lexer.read_char();

              // NOTE: New line break and make sure to cover the end of the input
              // NOTE: peek_token, get_token skips ahead of the token - not after the token - we CANNOT consume the whitespace after the token by default. This is done manually via the line_defer below SINCE THE END OF AN EXPRESSION CAN BE '\n'
              if (current_char == '\n' || current_char == 0) {
                goto line_defer;
              }

              Lexer::Peekable sym_token = lexer.peek_token(TokenGroup::SYMBOL);

              if (sym_token.get_type() == TokenType::SEMI_COLON) {
                lexer.eat_peekable(sym_token);
                goto line_defer;
              }

              // Ensure that '}' is NOT consumed
              if (sym_token.get_type() == TokenType::SYM_CLOSE_B) {
                goto line_defer;
              }

              std::string err_message = file_name + ':' + std::to_string(lexer.get_current_line()) + ':'
                + std::to_string(lexer.get_col()) + " Error: Expected '\\n', '}', or ';' at the end of expression";

              error_queue.push_back(
                SyntaxError(
                  std::move(err_message)
                )
              );
              // END: END OF LINE REQUIREMENT
          }

          continue;
        }

        if(keyword_token.get_type() == TokenType::KEYWORD_CONTINUE) {
          lexer.eat_peekable(keyword_token);

          SmartASTNode node_break = make_node<NodeContinue>(keyword_token.token);

          raw_block_node->push_back(std::move(node_break));

          // Back trace the block stack until the first control-flow (while, for) wins!
          // NOTE: Same logic applied for the continue keyword

          bool control_flow_loop_found = false;


          // for(size_t i = block_stack.size() - 1; i >= 0; i--) { // PLEASE NEVER USE the size_t in this loop like this
          for(size_t i = block_stack.size(); i > 0; i--) {
            BlockFrame& block_frame = block_stack[i - 1];
            // The first loop statement found in the outer block wins! Same logic is applied for the continue keyword
            if(block_frame.block_type == BlockType::WHILE) {
              control_flow_loop_found = true;
              break;
            }

            // Lambda should be a hard stop :)
            else if(block_frame.block_type == BlockType::LAMBDA) {
              break;
            }
            // TODO: else if(block_frame.block_type == BlockType::STATEMENT_BLOCK) SHOULD BE HARD STOP
            // However, definitely not. This should work:
            /*
              decl i = 0
              while(i < 10) {
                {
                  continue // Resulting in infinite loop
                }
                i = i + 1
              }
            */
          }


          if(!control_flow_loop_found) {
            error_queue.push_back(
              SyntaxError("No matching loop for the break at ...") // TODO: Improve the error message, of course
            );
          }
          {
              // START: END OF LINE REQUIREMENT
              lexer.skip_whitespace_except_newline();

              char current_char = lexer.read_char();

              // NOTE: New line break and make sure to cover the end of the input
              // NOTE: peek_token, get_token skips ahead of the token - not after the token - we CANNOT consume the whitespace after the token by default. This is done manually via the line_defer below SINCE THE END OF AN EXPRESSION CAN BE '\n'
              if (current_char == '\n' || current_char == 0) {
                goto line_defer;
              }

              Lexer::Peekable sym_token = lexer.peek_token(TokenGroup::SYMBOL);

              if (sym_token.get_type() == TokenType::SEMI_COLON) {
                lexer.eat_peekable(sym_token);
                goto line_defer;
              }

              // Ensure that '}' is NOT consumed
              if (sym_token.get_type() == TokenType::SYM_CLOSE_B) {
                goto line_defer;
              }

              std::string err_message = file_name + ':' + std::to_string(lexer.get_current_line()) + ':'
                + std::to_string(lexer.get_col()) + " Error: Expected '\\n', '}', or ';' at the end of expression";

              error_queue.push_back(
                SyntaxError(
                  std::move(err_message)
                )
              );
              // END: END OF LINE REQUIREMENT
          }
          continue;
        }

        if(keyword_token.get_type() == TokenType::KEYWORD_THROW) {
          lexer.eat_peekable(keyword_token);
          SmartASTNode node_throw = make_node<NodeThrow>(keyword_token.token);

          NodeThrow* raw_node_throw = node_cast<NodeThrow*>(node_throw.get());


          SmartASTNode expr = expression();

          raw_node_throw->set_expression(std::move(expr));


          raw_block_node->push_back(std::move(node_throw));
          {
              // START: END OF LINE REQUIREMENT
              lexer.skip_whitespace_except_newline();

              char current_char = lexer.read_char();

              // NOTE: New line break and make sure to cover the end of the input
              // NOTE: peek_token, get_token skips ahead of the token - not after the token - we CANNOT consume the whitespace after the token by default. This is done manually via the line_defer below SINCE THE END OF AN EXPRESSION CAN BE '\n'
              if (current_char == '\n' || current_char == 0) {
                goto line_defer;
              }

              Lexer::Peekable sym_token = lexer.peek_token(TokenGroup::SYMBOL);

              if (sym_token.get_type() == TokenType::SEMI_COLON) {
                lexer.eat_peekable(sym_token);
                goto line_defer;
              }

              // Ensure that '}' is NOT consumed
              if (sym_token.get_type() == TokenType::SYM_CLOSE_B) {
                goto line_defer;
              }

              std::string err_message = file_name + ':' + std::to_string(lexer.get_current_line()) + ':'
                + std::to_string(lexer.get_col()) + " Error: Expected '\\n', '}', or ';' at the end of expression";

              error_queue.push_back(
                SyntaxError(
                  std::move(err_message)
                )
              );
              // END: END OF LINE REQUIREMENT
          }

          continue;

        }


        if(keyword_token.get_type() == TokenType::KEYWORD_TRY) {
          lexer.eat_peekable(keyword_token);

          SmartASTNode node_try_catch = make_node<NodeTryCatchBlock>(keyword_token.token);

          NodeTryCatchBlock* raw_node_try_catch = node_cast<NodeTryCatchBlock*>(node_try_catch.get());

          // START: Parsing the Try statement body {}
          Lexer::Peekable open_block = lexer.peek_token(TokenGroup::SYMBOL);

          if (open_block.get_type() == TokenType::SYM_OPEN_B)
                  {
                    lexer.eat_peekable(open_block);

                    block_stack.push_back(
                        BlockFrame(BlockType::TRY));

                    SmartASTNode recursive_node_block = parse_block(true);

                    block_stack.pop_back();

                    NodeBlock *raw_recursive_node_block = node_cast<NodeBlock *>(recursive_node_block.get());

                    raw_node_try_catch->set_body(
                      std::move(raw_recursive_node_block->body)
                    );


                    Lexer::Peekable close_block = lexer.peek_token(TokenGroup::SYMBOL);

                    if (close_block.get_type() == TokenType::SYM_CLOSE_B)
                    {
                      lexer.eat_peekable(close_block);

                      Lexer::Peekable catch_block = lexer.peek_token(TokenGroup::KEYWORD);
                      if(catch_block.get_type() == TokenType::KEYWORD_CATCH) {
                        lexer.eat_peekable(catch_block);


                        SmartASTNode node_catch = make_node<NodeCatchBlock>(catch_block.token);

                        NodeCatchBlock* raw_node_catch = node_cast<NodeCatchBlock*>(node_catch.get());

                        BlockFrame catch_block_frame = BlockFrame(BlockType::CATCH);


          Lexer::Peekable open_cond = lexer.peek_token(TokenGroup::SYMBOL);

          if (open_cond.get_type() == TokenType::SYM_OPEN_P)
          {
            lexer.eat_peekable(open_cond);

            Lexer::Peekable param_name = lexer.peek_token(TokenGroup::IDENF);

            if(param_name.get_type() != TokenType::CONST_IDENF) {
              lexer.eat_peekable(param_name);

              error_queue.push_back(
                SyntaxError(
                  "Expected Identifer for the catch block at"
                )
              );
            } else {


              lexer.eat_peekable(param_name);

              SmartASTNode param_id = make_node_id(param_name.token, VarLookUpType::LOCAL);

              NodeId* raw_node_id = node_cast<NodeId*>(param_id.get());

              catch_block_frame.insert_var(raw_node_id->symbol_ref);

              raw_node_catch->set_catch_param_id(std::move(param_id));
            }



            Lexer::Peekable close_cond = lexer.peek_token(TokenGroup::SYMBOL);

            if (close_cond.get_type() == TokenType::SYM_CLOS_P)
            {
              lexer.eat_peekable(close_cond);
              Lexer::Peekable open_block = lexer.peek_token(TokenGroup::SYMBOL);

              if (open_block.get_type() == TokenType::SYM_OPEN_B)
              {
                lexer.eat_peekable(open_block);

                    block_stack.push_back(
                      std::move(catch_block_frame)
                    );
                    SmartASTNode recursive_node_block = parse_block(true);
                    block_stack.pop_back();

                    NodeBlock *raw_recursive_node_block = node_cast<NodeBlock *>(recursive_node_block.get());

                    raw_node_catch->set_body(
                      std::move(raw_recursive_node_block->body)
                    );

                    Lexer::Peekable close_block = lexer.peek_token(TokenGroup::SYMBOL);

                    if (close_block.get_type() == TokenType::SYM_CLOSE_B)
                    {
                      lexer.eat_peekable(close_block);
                      raw_node_try_catch->set_catch_block(
                        std::move(node_catch)
                      );
                      raw_block_node->push_back(std::move(node_try_catch));
                      continue;
                    } else {
                        error_queue.push_back(
                          SyntaxError("Expected Catch Block #1"));
                    }
              }
              else {
                        error_queue.push_back(
                          SyntaxError("Expected Catch Block #2"));
              }
            }
            else {
                        error_queue.push_back(
                          SyntaxError("Expected Catch Block #3"));
            }
          }
          else {
                        error_queue.push_back(
                          SyntaxError("Expected Catch Block #4"));
          }

        }


                      else {
                        error_queue.push_back(
                          SyntaxError("Expected Catch Block #5"));
                      }

                    }
                    else
                    {
                      std::string err_message = "Expected '}' at the end of input for " + std::string("'") + open_block.get_val() + "'" + " at LINE: " + std::to_string(open_block.get_line()) + " Column: " + std::to_string(open_block.get_col());

                      error_queue.push_back(
                          SyntaxError(
                              std::move(err_message)));
                    }
                  }
                  else
                  {
                    std::string err_message = "The Try statement missing body";

                    error_queue.push_back(
                        SyntaxError(
                            std::move(err_message)));
                  }

        }

        if(keyword_token.get_type() == TokenType::KEYWORD_RETURN) {
          lexer.eat_peekable(keyword_token);

          SmartASTNode node_return = make_node<NodeReturn>(keyword_token.token);
          NodeReturn* raw_node_return = node_cast<NodeReturn*>(node_return.get());

          SmartASTNode expr = expression();

          raw_node_return->set_expression(std::move(expr));

          raw_block_node->push_back(std::move(node_return));

          // Back trace the block stack until the first function scope (func) wins!

          bool func_scope_found = false;


          // for(size_t i = block_stack.size() - 1; i >= 0; i--) { // PLEASE NEVER USE the size_t in this loop like this
          for(size_t i = block_stack.size(); i > 0; i--) {
            BlockFrame& block_frame = block_stack[i - 1];
            if(
              block_frame.block_type == BlockType::FUNC ||
              block_frame.block_type == BlockType::LAMBDA // Lambda treated as standard function
            ) {
              func_scope_found = true;
              break;
            }
            // TODO: else if(block_frame.block_type == BlockType::STATEMENT_BLOCK) SHOULD BE HARD STOP
            // However, definitely not. This should work:
            /*
              func func1() {
                {
                  decl a = 1;
                  return a;
                }
              }
            */
          }


          if(!func_scope_found) {
            error_queue.push_back(
              SyntaxError("Return outside of function reach at ...") // TODO: Improve the error message, of course
            );
          }

          continue;
        }


        // Note that the function definition is only possible at the TOP LEVEL
        // or use (block_stack.back().block_type == BlockType::TOP_LEVEL) Logic since that is also a stack - just like a call frame of a recursive call
        if(!nested && keyword_token.get_type() == TokenType::KEYWORD_FUNC) {
          // Consume FUNC
          lexer.eat_peekable(keyword_token);

          Lexer::Peekable func_id = lexer.peek_token(TokenGroup::IDENF);

          if(func_id.get_type() == TokenType::CONST_IDENF) {
            // Consume function id/function name
            lexer.eat_peekable(func_id);
            std::string function_name = func_id.get_val();

            // Extract the (conditional) via Lexer
            Lexer::Peekable open_cond = lexer.peek_token(TokenGroup::SYMBOL);

            if (open_cond.get_type() == TokenType::SYM_OPEN_P)
            {
              lexer.eat_peekable(open_cond);

              SmartASTNode func_node = make_node<NodeFunction>(open_cond.token);

              NodeFunction *raw_func_node = node_cast<NodeFunction *>(func_node.get());

              size_t function_name_sym = context->insert_if_not_and_get_symbol_offset(function_name);

              raw_func_node->set_function_name(function_name);
              raw_func_node->set_symbol_ref(
                function_name_sym
              );

              if(
                block_stack.size() != 0
              ) {
                assert(
                  block_stack.back().block_type == BlockType::TOP_LEVEL
                );

                block_stack.back().insert_var(function_name_sym);
              }



              BlockFrame block_frame = BlockFrame(BlockType::FUNC);

              // Parsing function parameters and the (arg1, args2) logic
              while (1)
              {
                Lexer::Peekable postfix_closed_call = lexer.peek_token(TokenGroup::SYMBOL);

                // Finised parsing the function parameters
                if (postfix_closed_call.get_type() == TokenType::SYM_CLOS_P)
                {
                  lexer.eat_peekable(postfix_closed_call);

                  // START: Parsing Function Body {}
                  Lexer::Peekable open_block = lexer.peek_token(TokenGroup::SYMBOL);

                  if (open_block.get_type() == TokenType::SYM_OPEN_B)
                  {
                    lexer.eat_peekable(open_block);

                    block_stack.push_back(
                      std::move(block_frame)
                    );

                    SmartASTNode recursive_node_block = parse_block(true);
                    block_stack.pop_back();

                    NodeBlock *raw_recursive_node_block = node_cast<NodeBlock *>(recursive_node_block.get());

                    raw_func_node->set_body(
                      std::move(raw_recursive_node_block->body)
                    );


                    Lexer::Peekable close_block = lexer.peek_token(TokenGroup::SYMBOL);

                    if (close_block.get_type() == TokenType::SYM_CLOSE_B)
                    {
                      // NOTE: FuncDef Node Block appended only when there are no Lexical/Syntax Errors!
                      raw_block_node->push_back(std::move(func_node));
                      lexer.eat_peekable(close_block);
                    }
                    else
                    {
                      std::string err_message = "Expected '}' at the end of input for " + std::string("'") + open_block.get_val() + "'" + " at LINE: " + std::to_string(open_block.get_line()) + " Column: " + std::to_string(open_block.get_col());

                      error_queue.push_back(
                          SyntaxError(
                              std::move(err_message)));
                    }
                  }
                  else
                  {
                    std::string err_message = "The If keyword missing body";

                    error_queue.push_back(
                        SyntaxError(
                            std::move(err_message)));
                  }
                  // END: Parsing Function Body {}

                  break;
                }


                Lexer::Peekable param_name = lexer.peek_token(TokenGroup::IDENF);

                if(param_name.get_type() != TokenType::CONST_IDENF) {
                  error_queue.push_back(
                    SyntaxError(
                      "Expected Identifer for a function parameter at"
                    )
                  );
                } else {

                  lexer.eat_peekable(param_name);

                  SmartASTNode param_id = make_node_id(param_name.token, VarLookUpType::LOCAL);

                  NodeId* raw_node_id = node_cast<NodeId*>(param_id.get());

                  block_frame.insert_var(raw_node_id->symbol_ref);

                  raw_func_node->add_param(std::move(param_id));
                }


                Lexer::Peekable sym_comma = lexer.peek_token(TokenGroup::SYMBOL);
                if (sym_comma.get_type() == TokenType::SYM_COMMA)
                {

                  lexer.eat_peekable(sym_comma);
                  continue;
                }
                else if (sym_comma.get_type() != TokenType::SYM_CLOS_P)
                {
                  std::string err_message = "Error while parsing the function parameters at";
                  error_queue.push_back(
                      SyntaxError(std::move(err_message)));
                  break;
                }
              }
            }
            else
            {
              std::string err_message = "Error while parsing the function parameters at";
              error_queue.push_back(
                  SyntaxError(std::move(err_message)));
            }
          } else {
            std::string err_message = "Function Name Missing at";
            error_queue.push_back(
                SyntaxError(std::move(err_message)));
          }

        }
        else if(keyword_token.get_type() == TokenType::KEYWORD_IF) {
          SmartASTNode conditional_sequence_block = parse_conditional_sequence(keyword_token);

          raw_block_node->push_back(std::move(conditional_sequence_block));

        }
        else if(keyword_token.get_type() == TokenType::KEYWORD_WHILE) { // NOTE THAT THIS LOGIC IS HEAVILY UNIT-TESTED AND THE SAME LOGIC IS APPLIED FOR THE IF STATEMENT
          // Consume WHILE
          lexer.eat_peekable(keyword_token);

          // Extract the (conditional) via Lexer
          Lexer::Peekable open_cond = lexer.peek_token(TokenGroup::SYMBOL);

          if (open_cond.get_type() == TokenType::SYM_OPEN_P)
          {
            lexer.eat_peekable(open_cond);
            SmartASTNode expression_node = expression();

            Lexer::Peekable close_cond = lexer.peek_token(TokenGroup::SYMBOL);

            if (close_cond.get_type() == TokenType::SYM_CLOS_P)
            {
              lexer.eat_peekable(close_cond);
              Lexer::Peekable open_block = lexer.peek_token(TokenGroup::SYMBOL);

              if (open_block.get_type() == TokenType::SYM_OPEN_B)
              {
                lexer.eat_peekable(open_block);

                block_stack.push_back(
                  BlockFrame(BlockType::WHILE)
                );
                SmartASTNode recursive_node_block = parse_block(true);
                block_stack.pop_back();

                NodeBlock* raw_recursive_node_block = node_cast<NodeBlock*>(recursive_node_block.get());

                SmartASTNode while_node_block = make_node<NodeWhileBlock>(keyword_token.token);
                NodeWhileBlock* raw_while_node_block = node_cast<NodeWhileBlock*>(while_node_block.get());

                raw_while_node_block->set_condition(std::move(expression_node));
                raw_while_node_block->set_body(std::move(raw_recursive_node_block->body));

                raw_block_node->push_back(std::move(while_node_block));

                Lexer::Peekable close_block = lexer.peek_token(TokenGroup::SYMBOL);

                if(close_block.get_type() == TokenType::SYM_CLOSE_B) {
                  lexer.eat_peekable(close_block);
                } else {
                  std::string err_message = "Expected '}' at the end of input for "
                    + std::string("'") + open_block.get_val() + "'"
                    + " at LINE: " + std::to_string(open_block.get_line())
                    + " Column: " + std::to_string(open_block.get_col());

                  error_queue.push_back(
                    SyntaxError(
                      std::move(err_message)
                    )
                  );
                }

              } else {
                std::string err_message = "While keyword missing body";

                error_queue.push_back(
                  SyntaxError(
                    std::move(err_message)
                  )
                );

              }
            }
            else
            {
              std::string err_message = "Expected Closing ')' conditional expression"
                + std::string(" at LINE: ") + std::to_string(close_cond.get_line())
                + std::string(" Column: " ) + std::to_string(close_cond.get_col());

              error_queue.push_back(
                SyntaxError(
                  std::move(err_message)
                )
              );
            }
          } else {
          std::string err_message = file_name + ':' + std::to_string(open_cond.get_line()) + ':'
            + std::to_string(open_cond.get_col()) + " Error: Expected conditional expression for While loop";

            error_queue.push_back(
              SyntaxError(
                std::move(err_message)
              )
            );

          }

        }
        else if(keyword_token.get_type() == TokenType::KEYWORD_DECL) {
          // Consume decl
          lexer.eat_peekable(keyword_token);

          Lexer::Peekable decl_name = lexer.peek_token(TokenGroup::IDENF);

          if(decl_name.get_type() == TokenType::CONST_IDENF) {
            lexer.eat_peekable(decl_name);


          // START: VAR SCOPE INSERTION - Within the currently pushed block frame
          if(block_stack.size() != 0) {

            BlockFrame& block_frame = block_stack.back();

            size_t decl_symbol_ref = context->insert_if_not_and_get_symbol_offset(
              decl_name.get_val()
            );

            block_frame.insert_var(decl_symbol_ref);

          }
          // END: VAR SCOPE INSERTION

            Lexer::Peekable init_sym = lexer.peek_token(TokenGroup::OPERATOR);

            if(init_sym.get_type() == TokenType::OP_ASSIGNMENT) {
              lexer.eat_peekable(init_sym);

              const std::string& decl_id = decl_name.get_val();

              SmartASTNode expr = assignment_expression();

              SmartASTNode decl_node = make_node<NodeDecl>(decl_name.token);

              NodeDecl* raw_decl_node = node_cast<NodeDecl*>(decl_node.get());

              raw_decl_node->set_expression(std::move(expr));

              raw_decl_node->set_name(decl_id);

              raw_decl_node->set_symbol_ref(
                context->insert_if_not_and_get_symbol_offset(decl_id)
              );


              raw_block_node->push_back(std::move(decl_node));

              // START: END OF LINE REQUIREMENT
              lexer.skip_whitespace_except_newline();

              char current_char = lexer.read_char();

              // NOTE: New line break and make sure to cover the end of the input
              // NOTE: peek_token, get_token skips ahead of the token - not after the token - we CANNOT consume the whitespace after the token by default. This is done manually via the line_defer below SINCE THE END OF AN EXPRESSION CAN BE '\n'
              if (current_char == '\n' || current_char == 0) {
                goto line_defer;
              }

              Lexer::Peekable sym_token = lexer.peek_token(TokenGroup::SYMBOL);

              if (sym_token.get_type() == TokenType::SEMI_COLON) {
                lexer.eat_peekable(sym_token);
                goto line_defer;
              }

              // Ensure that '}' is NOT consumed
              if (sym_token.get_type() == TokenType::SYM_CLOSE_B) {
                goto line_defer;
              }

              std::string err_message = file_name + ':' + std::to_string(lexer.get_current_line()) + ':'
                + std::to_string(lexer.get_col()) + " Error: Expected '\\n', '}', or ';' at the end of expression";

              error_queue.push_back(
                SyntaxError(
                  std::move(err_message)
                )
              );
              // END: END OF LINE REQUIREMENT

            }
            else {
              error_queue.push_back(
                SyntaxError("Declaration missing the init at")
              );
            }

          }
          else {
            error_queue.push_back(
              SyntaxError("Variable Declaration missing the name at")
            );

          }

        }
        else {
          SmartASTNode expression_node = expression();
          raw_block_node->push_back(std::move(expression_node));

          // START: END OF LINE REQUIREMENT
          lexer.skip_whitespace_except_newline();

          char current_char = lexer.read_char();

          // NOTE: New line break and make sure to cover the end of the input
          // NOTE: peek_token, get_token skips ahead of the token - not after the token - we CANNOT consume the whitespace after the token by default. This is done manually via the line_defer below SINCE THE END OF AN EXPRESSION CAN BE '\n'
          if (current_char == '\n' || current_char == 0) {
            goto line_defer;
          }

          Lexer::Peekable sym_token = lexer.peek_token(TokenGroup::SYMBOL);

          if (sym_token.get_type() == TokenType::SEMI_COLON) {
            lexer.eat_peekable(sym_token);
            goto line_defer;
          }

          // Ensure that '}' is NOT consumed
          if (sym_token.get_type() == TokenType::SYM_CLOSE_B) {
            goto line_defer;
          }

          std::string err_message = file_name + ':' + std::to_string(lexer.get_current_line()) + ':'
            + std::to_string(lexer.get_col()) + " Error: Expected '\\n', '}', or ';' at the end of expression";

          error_queue.push_back(
            SyntaxError(
              std::move(err_message)
            )
          );

          // END: END OF LINE REQUIREMENT

        }


        line_defer: {
          // NOTE: Eat up white space on each expression line. Otherwise, the compiler results in fatal: "Terminated: Unexpected null character at LINE"
          // NOTE: NOT NEEDED DUE TO else if(peek_block_token.get_type() == TokenType::NULL_CHAR). However, it is a plus to skip/consume whitespace ahead of time for performance reasons
          lexer.skip_whitespace();
        }



      }

      // print out the status
      // state.print();

      return block_node;
    }

    template<class BranchBlockT>
    SmartASTNode parse_branch_block(Lexer::Peekable& keyword_token, BlockType branch_type) {
      assert(
        keyword_token.get_type() == TokenType::KEYWORD_IF ||
        keyword_token.get_type() == TokenType::KEYWORD_ELSE_IF
      );

      std::string branch_name;

      if(branch_type == BlockType::IF) {
        branch_name = "If";
      }
      if(branch_type == BlockType::ELSE_IF) {
        branch_name = "Else If";
      }

      // Consume "If" or "else if"
      lexer.eat_peekable(keyword_token);

      // Parsing Criteria: "BRANCH(CONDITIONAL) + '{' body_entry '}'"


      // Extract the (conditional) via Lexer
      Lexer::Peekable open_cond = lexer.peek_token(TokenGroup::SYMBOL);


      if (open_cond.get_type() == TokenType::SYM_OPEN_P)
      {
        lexer.eat_peekable(open_cond);
        SmartASTNode expression_node = expression();

        Lexer::Peekable close_cond = lexer.peek_token(TokenGroup::SYMBOL);

        if (close_cond.get_type() == TokenType::SYM_CLOS_P)
        {
          lexer.eat_peekable(close_cond);
          Lexer::Peekable open_block = lexer.peek_token(TokenGroup::SYMBOL);

          if (open_block.get_type() == TokenType::SYM_OPEN_B)
          {
            lexer.eat_peekable(open_block);

            block_stack.push_back(
                BlockFrame(branch_type)
            );
            SmartASTNode recursive_node_block = parse_block(true);
            block_stack.pop_back();

            NodeBlock *raw_recursive_node_block = node_cast<NodeBlock *>(recursive_node_block.get());

            SmartASTNode if_node_block = make_node<BranchBlockT>(keyword_token.token);
            BranchBlockT *raw_if_node_block = node_cast<BranchBlockT *>(if_node_block.get());

            raw_if_node_block->set_condition(std::move(expression_node));
            raw_if_node_block->set_body(std::move(raw_recursive_node_block->body));


            Lexer::Peekable close_block = lexer.peek_token(TokenGroup::SYMBOL);

            // TODO: Refactor these if/else statements for maintaince and readablity with "Early Returns" with "!=" JNE
            if (close_block.get_type() == TokenType::SYM_CLOSE_B)
            {
              lexer.eat_peekable(close_block);
              return if_node_block;
            }
            else
            {
              std::string err_message = "Expected '}' at the end of input for " + std::string("'") + open_block.get_val() + "'" + " at LINE: " + std::to_string(open_block.get_line()) + " Column: " + std::to_string(open_block.get_col());

              error_queue.push_back(
                  SyntaxError(
                      std::move(err_message)));

            }
          }
          else
          {
            std::string err_message = "The " + branch_name + " keyword missing body";

            error_queue.push_back(
                SyntaxError(
                    std::move(err_message)));

          }
        }
        else
        {
          std::string err_message = "Expected Closing ')' conditional expression" + std::string(" at LINE: ") + std::to_string(close_cond.get_line()) + std::string(" Column: ") + std::to_string(close_cond.get_col());

          error_queue.push_back(
              SyntaxError(
                  std::move(err_message)));
        }
      }
      else
      {
        std::string err_message = file_name + ':' + std::to_string(open_cond.get_line()) + ':' + std::to_string(open_cond.get_col()) + " Error: Expected conditional expression for the " + branch_name + " Statement";

        error_queue.push_back(
            SyntaxError(
                std::move(err_message)));
      }

      return make_node<ASTNode>(NodeType::INVALID, keyword_token.token);

    }

    SmartASTNode parse_else_branch_block(Lexer::Peekable& keyword_token) {
      assert(
        keyword_token.get_type() == TokenType::KEYWORD_ELSE
      );


      // Consume "else"
      lexer.eat_peekable(keyword_token);

          Lexer::Peekable open_block = lexer.peek_token(TokenGroup::SYMBOL);

          if (open_block.get_type() == TokenType::SYM_OPEN_B)
          {
            lexer.eat_peekable(open_block);

            block_stack.push_back(
                BlockFrame(BlockType::ELSE)
            );
            SmartASTNode recursive_node_block = parse_block(true);
            block_stack.pop_back();

            NodeBlock *raw_recursive_node_block = node_cast<NodeBlock *>(recursive_node_block.get());

            SmartASTNode if_node_block = make_node<NodeElseBlock>(keyword_token.token);
            NodeElseBlock *raw_if_node_block = node_cast<NodeElseBlock *>(if_node_block.get());

            raw_if_node_block->set_body(std::move(raw_recursive_node_block->body));


            Lexer::Peekable close_block = lexer.peek_token(TokenGroup::SYMBOL);

            // TODO: Refactor these if/else statements for maintaince and readablity with "Early Returns" with "!=" JNE
            if (close_block.get_type() == TokenType::SYM_CLOSE_B)
            {
              lexer.eat_peekable(close_block);
              return if_node_block;
            }
            else
            {
              std::string err_message = "Expected '}' at the end of input for " + std::string("'") + open_block.get_val() + "'" + " at LINE: " + std::to_string(open_block.get_line()) + " Column: " + std::to_string(open_block.get_col());

              error_queue.push_back(
                  SyntaxError(
                      std::move(err_message)));

            }
          }
          else
          {
            std::string err_message = "The Else keyword missing body";

            error_queue.push_back(
                SyntaxError(
                    std::move(err_message)));

          }

      return make_node<ASTNode>(NodeType::INVALID, keyword_token.token);

    }

    SmartASTNode parse_conditional_sequence(Lexer::Peekable& keyword_token) {

      // THE "IF/ELSE IF/ELSE BRANCH" BLOCK MUST START WITH AN IF STATEMENT
      assert(
        keyword_token.get_type() == TokenType::KEYWORD_IF
      );

      // Parsing Criteria: "IF(CONDITIONAL) + '{' body_entry '}'"

      SmartASTNode conditional_sequence_block = make_node<NodeConditionalSequence>(keyword_token.token);

      NodeConditionalSequence* raw_conditional_sequence_block = node_cast<NodeConditionalSequence*>(conditional_sequence_block.get());

      // THE "IF/ELSE IF/ELSE BRANCH" BLOCK MUST START WITH AN IF STATEMENT
      SmartASTNode if_node_block = parse_branch_block<NodeIfBlock>(keyword_token, BlockType::IF);

      raw_conditional_sequence_block->push_back(std::move(if_node_block));

      while(1) {
        Lexer::Peekable else_if_token = lexer.peek_token(TokenGroup::KEYWORD);

        if(else_if_token.get_type() == TokenType::KEYWORD_ELSE_IF) {
          SmartASTNode else_if_node_block = parse_branch_block<NodeElseIfBlock>(else_if_token, BlockType::ELSE_IF);
          raw_conditional_sequence_block->push_back(std::move(else_if_node_block));

        } else {
          break;
        }

      }

      Lexer::Peekable else_token = lexer.peek_token(TokenGroup::KEYWORD);

      if(else_token.get_type() == TokenType::KEYWORD_ELSE) {
        SmartASTNode else_node_block = parse_else_branch_block(else_token);
        raw_conditional_sequence_block->push_back(std::move(else_node_block));
      }



      return conditional_sequence_block;

    }

    SmartASTNode parse_expression()
    {
      assert(context != nullptr);

      return expression();
    }

    SmartASTNode expression()
    {
      return expression_comma();
    }

    SmartASTNode expression_comma() {
      SmartASTNode left = assignment_expression();

      LOOP
      {
        Lexer::Peekable sym_token = lexer.peek_token(TokenGroup::SYMBOL);


        switch(sym_token.get_type()) {
          case TokenType::SYM_COMMA: {
            lexer.eat_peekable(sym_token);

            // TODO: Maybe refactor this to be an iteractive loop, like the function arguments?

            SmartASTNode expr_comma = make_node<NodeExpressionComma>(sym_token.token);

            NodeExpressionComma* raw_expr_comm = node_cast<NodeExpressionComma*>(expr_comma.get());

            raw_expr_comm->push_back(std::move(left));

            // while(1) {
              // Lexer::Peekable sym_token = lexer.peek_token(TokenGroup::SYMBOL);

            SmartASTNode expr = assignment_expression();

            raw_expr_comm->push_back(std::move(expr));

              /*
              if(sym_token.get_type() == TokenType::SYM_COMMA) {
                lexer.eat_peekable(sym_token);
                continue;
              } else {
                break; // while (1)
              }
              */






            left = std::move(expr_comma);

            break;
          }
          default: {
            return left;
          }

        }
      }

    }

    SmartASTNode assignment_expression() {
      SmartASTNode left = conditional_expression();

      LOOP
      {
        Lexer::Peekable op_token = lexer.peek_token(TokenGroup::OPERATOR);

        switch(op_token.get_type()) {
          case TokenType::OP_ASSIGNMENT: {


            if(determineNodeValue(left) == ValueCategory::RVALUE) {
              error_queue.push_back(
                SyntaxError("RValue not assignable at " + op_token.get_loc())
              );
            }

            lexer.eat_peekable(op_token);
            
            ASTNode* left_node = left.get();

            // TODO: MAP OUT THE DIFFERENCE BETWEEN STORE_BINARY_SUBSCRIPT AND STORE_MEMBER_SUBSCRIPT
            // TODO: STORE_BINARY_SUBSCRIPT FOR A HASH TABLE

            /*
             Trasforming "a.b" -> GetMember(
                          obj_or_expr=Id(value="a"),
                          member_id="Id(value=b)
                        )
                        INTO
                        "a.b = 1" -> StoreMember(
                          obj_or_expr=Id(value="a"), 
                          subscript_member_id=Id(value="b"), 
                          expr_to_store=Num(value="1")
                        )
                        // This is the case because these are two entirely separate operations in order to avoid double lookup problem and creating an in-memory place holder entry, that is non-existent.
                        // This is a widely known issue of C++ operator[] for hash table implementations
                        // For more, see: https://en.cppreference.com/cpp/container/unordered_map/operator_at
                        // Also, see Material/01.py for more examples.
             )
            */
            if(left_node->node_type == NodeType::MEMBER_ACCESS) {
              NodeGetMember* get_member_node = node_cast<NodeGetMember*>(left_node);

              SmartASTNode right = assignment_expression();

              SmartASTNode left_store_subscript = make_node<NodeStoreMember>(op_token.token);

              // At this point, this node is not NodeAssignment anymore. It becomes NodeStoreMember
              NodeStoreMember* raw_left_store_subscript = node_cast<NodeStoreMember*>(left_store_subscript.get());

              raw_left_store_subscript->obj_or_expr = std::move(get_member_node->obj_or_expr);
              raw_left_store_subscript->subscript_member_id = std::move(get_member_node->member_identifier);
              raw_left_store_subscript->expr_to_store = std::move(right);

              left = std::move(left_store_subscript);
            }

            else if(left_node->node_type == NodeType::GET_SUBSCRIPT) {
              NodeGetSubscript* get_member_node = node_cast<NodeGetSubscript*>(left_node);

              SmartASTNode right = assignment_expression();

              SmartASTNode left_store_subscript = make_node<NodeStoreSubscript>(op_token.token);

              // At this point, this node is not NodeAssignment anymore. It becomes NodeStoreSubscript
              NodeStoreSubscript* raw_left_store_subscript = node_cast<NodeStoreSubscript*>(left_store_subscript.get());

              raw_left_store_subscript->obj_or_expr = std::move(get_member_node->obj_or_expr);
              raw_left_store_subscript->subscript_expr = std::move(get_member_node->subscript_expr);
              raw_left_store_subscript->expr_to_store = std::move(right);

              left = std::move(left_store_subscript);

            } else {
              // Ensure the recursion right associativity since the assignment expressions should be evaluated from left to right
              SmartASTNode right = assignment_expression();

              SmartASTNode left_assign = make_node<NodeAssignment>(op_token.token);

              NodeAssignment* raw_left = node_cast<NodeAssignment*>(left_assign.get());

              raw_left->insert_left(std::move(left));
              raw_left->insert_right(std::move(right));

              left = std::move(left_assign);
            }

            break;
          }
          case TokenType::SUM_ASSIGNMENT: {


            if(determineNodeValue(left) == ValueCategory::RVALUE) {
              error_queue.push_back(
                SyntaxError("RValue not assignable at " + op_token.get_loc())
              );
            }

            lexer.eat_peekable(op_token);
            
            // ASTNode* left_node = left.get();

            // TODO: MAP OUT THE DIFFERENCE BETWEEN STORE_BINARY_SUBSCRIPT AND STORE_MEMBER_SUBSCRIPT
            // TODO: STORE_BINARY_SUBSCRIPT FOR A HASH TABLE

            /*
             Trasforming "a.b" -> GetMember(
                          obj_or_expr=Id(value="a"),
                          member_id="Id(value=b)
                        )
                        INTO
                        "a.b = 1" -> StoreMember(
                          obj_or_expr=Id(value="a"), 
                          subscript_member_id=Id(value="b"), 
                          expr_to_store=Num(value="1")
                        )
                        // This is the case because these are two entirely separate operations in order to avoid double lookup problem and creating an in-memory place holder entry, that is non-existent.
                        // This is a widely known issue of C++ operator[] for hash table implementations
                        // For more, see: https://en.cppreference.com/cpp/container/unordered_map/operator_at
                        // Also, see Material/01.py for more examples.
             )
            */
              // Ensure the recursion right associativity since the assignment expressions should be evaluated from left to right
              SmartASTNode right = assignment_expression();

              SmartASTNode left_assign = make_node<NodeSumAssignment>(op_token.token);

              NodeSumAssignment* raw_left = node_cast<NodeSumAssignment*>(left_assign.get());

              raw_left->insert_left(std::move(left));
              raw_left->insert_right(std::move(right));

              left = std::move(left_assign);

            break;
          }
          default: {
            return left;
          }

        }
      }

    }

    SmartASTNode conditional_expression() {
      SmartASTNode condition = logical_or_expression();

      LOOP
      {
        Lexer::Peekable op_token = lexer.peek_token(TokenGroup::SYMBOL);


        switch(op_token.get_type()) {
          case TokenType::QUESTION_MARK: {
            lexer.eat_peekable(op_token);

            SmartASTNode ternary_expr = make_node<NodeTernary>(op_token.token);

            NodeTernary* raw_ternary_expr = node_cast<NodeTernary*>(ternary_expr.get());

            raw_ternary_expr->set_condition(std::move(condition));

            SmartASTNode left = assignment_expression();


            Lexer::Peekable sym_token = lexer.peek_token(TokenGroup::SYMBOL);

            if(sym_token.get_type() == TokenType::COLON) {
              lexer.eat_peekable(sym_token);

              SmartASTNode right = assignment_expression();
              raw_ternary_expr->insert_left(std::move(left));
              raw_ternary_expr->insert_right(std::move(right));

            } else {
              error_queue.push_back(SyntaxError("Error #COLON #1"));
            }

            condition = std::move(ternary_expr);
            break;
          }
          default: {
            return condition;
          }

        }
      }

    }

    SmartASTNode logical_or_expression() {
      SmartASTNode left = logical_and_expression();

      LOOP
      {
        Lexer::Peekable op_token = lexer.peek_token(TokenGroup::OPERATOR);


        switch(op_token.get_type()) {
          case TokenType::OP_LOGICAL_OR: {
            lexer.eat_peekable(op_token);

            SmartASTNode right = logical_and_expression();

            SmartASTNode left_logical_or = make_node<NodeLogicalOr>(op_token.token);

            NodeLogicalOr* raw_left = node_cast<NodeLogicalOr*>(left_logical_or.get());

            raw_left->insert_left(std::move(left));
            raw_left->insert_right(std::move(right));

            left = std::move(left_logical_or);
            break;
          }
          default: {
            return left;
          }

        }
      }

    }

    SmartASTNode logical_and_expression() {
      SmartASTNode left = relational_expression_equal_to();

      LOOP
      {
        Lexer::Peekable op_token = lexer.peek_token(TokenGroup::OPERATOR);


        switch(op_token.get_type()) {
          case TokenType::OP_LOGICAL_AND: {
            lexer.eat_peekable(op_token);

            SmartASTNode right = relational_expression_equal_to();

            SmartASTNode left_logical_and = make_node<NodeLogicalAnd>(op_token.token);

            NodeLogicalAnd* raw_left = node_cast<NodeLogicalAnd*>(left_logical_and.get());

            raw_left->insert_left(std::move(left));
            raw_left->insert_right(std::move(right));

            left = std::move(left_logical_and);
            break;
          }
          default: {
            return left;
          }

        }
      }

    }

    SmartASTNode relational_expression_equal_to() {
      SmartASTNode left = relational_expression_or_equal_to();

      LOOP
      {
        Lexer::Peekable op_token = lexer.peek_token(TokenGroup::OPERATOR);


        switch(op_token.get_type()) {
          case TokenType::OP_EQUAL_TO: {
            lexer.eat_peekable(op_token);

            SmartASTNode right = relational_expression_or_equal_to();

            SmartASTNode left_eq_to = make_node<NodeEqualTo>(op_token.token);

            NodeEqualTo* raw_left = node_cast<NodeEqualTo*>(left_eq_to.get());

            raw_left->insert_left(std::move(left));
            raw_left->insert_right(std::move(right));

            left = std::move(left_eq_to);
            break;

          }
          case TokenType::OP_NOT_EQUAL_TO: {
            lexer.eat_peekable(op_token);

            SmartASTNode right = relational_expression_or_equal_to();

            SmartASTNode left_not_eq_to = make_node<NodeNotEqualTo>(op_token.token);

            NodeNotEqualTo* raw_left = node_cast<NodeNotEqualTo*>(left_not_eq_to.get());

            raw_left->insert_left(std::move(left));
            raw_left->insert_right(std::move(right));

            left = std::move(left_not_eq_to);
            break;

          }
          default: {
            return left;
          }

        }
      }

    }


    SmartASTNode relational_expression_or_equal_to() {
      SmartASTNode left = additive_expression();

      LOOP
      {
        Lexer::Peekable op_token = lexer.peek_token(TokenGroup::OPERATOR);


        switch(op_token.get_type()) {
          case TokenType::OP_LESS_THAN: {
            lexer.eat_peekable(op_token);

            SmartASTNode right = additive_expression();

            SmartASTNode left_less_than = make_node<NodeLessThan>(op_token.token);

            NodeLessThan* raw_left = node_cast<NodeLessThan*>(left_less_than.get());

            raw_left->insert_left(std::move(left));
            raw_left->insert_right(std::move(right));

            left = std::move(left_less_than);
            break;

          }
          case TokenType::OP_GREATER_THAN: {
            lexer.eat_peekable(op_token);

            SmartASTNode right = additive_expression();

            SmartASTNode left_greater_than = make_node<NodeGreaterThan>(op_token.token);

            NodeGreaterThan* raw_left = node_cast<NodeGreaterThan*>(left_greater_than.get());

            raw_left->insert_left(std::move(left));
            raw_left->insert_right(std::move(right));

            left = std::move(left_greater_than);
            break;

          }
          case TokenType::OP_EQ_GREATER_THAN: {
            lexer.eat_peekable(op_token);

            SmartASTNode right = additive_expression();

            SmartASTNode left_greater_than_eq_to = make_node<NodeGreaterThanEqualTo>(op_token.token);

            NodeGreaterThanEqualTo* raw_left = node_cast<NodeGreaterThanEqualTo*>(left_greater_than_eq_to.get());

            raw_left->insert_left(std::move(left));
            raw_left->insert_right(std::move(right));

            left = std::move(left_greater_than_eq_to);
            break;

          }
          case TokenType::OP_EQ_LESS_THAN: {
            lexer.eat_peekable(op_token);

            SmartASTNode right = additive_expression();

            SmartASTNode left_less_than_eq_to = make_node<NodeLessThanEqualTo>(op_token.token);

            NodeLessThanEqualTo* raw_left = node_cast<NodeLessThanEqualTo*>(left_less_than_eq_to.get());

            raw_left->insert_left(std::move(left));
            raw_left->insert_right(std::move(right));

            left = std::move(left_less_than_eq_to);
            break;

          }
          default: {
            return left;
          }

        }

      }


      return left;

    }

    SmartASTNode additive_expression()
    {
      SmartASTNode left = multiplicative_expression();

      LOOP
      {
        // TODO: Consider something that would work like this: peek_token(PLUS | MINUS)
        // The solution, for now, is to do TokenGroup::ANY for primary and have a switch case
        Lexer::Peekable op_token = lexer.peek_token(TokenGroup::OPERATOR);

        // std::cout << (token.get_type() == TokenType::INVALID) << std::endl;

        switch (op_token.get_type())
        {
        case TokenType::OP_PLUS:
        {
          lexer.eat_peekable(op_token);

          SmartASTNode right = multiplicative_expression();


          SmartASTNode left_additive = make_node<NodeAdditive>(op_token.token);

          NodeAdditive* raw_left = node_cast<NodeAdditive*>(left_additive.get());

          // Shift left and right nodes
          raw_left->insert_left(std::move(left));
          raw_left->insert_right(std::move(right));

          left = std::move(left_additive);

          break;
        }
        case TokenType::OP_MINUS:
        {
          lexer.eat_peekable(op_token);

          SmartASTNode right = multiplicative_expression();


          SmartASTNode left_subtract = make_node<NodeSubtract>(op_token.token);

          NodeSubtract* raw_left = node_cast<NodeSubtract*>(left_subtract.get());

          // Shift left and right nodes
          raw_left->insert_left(std::move(left));
          raw_left->insert_right(std::move(right));

          left = std::move(left_subtract);

          break;
        }
        default:
          return left;
        }
      }

      return left;
    }

    SmartASTNode multiplicative_expression()
    {
      SmartASTNode left = unary_expression();

      LOOP
      {
        Lexer::Peekable op_token = lexer.peek_token(TokenGroup::OPERATOR);

        switch (op_token.get_type())
        {
        case TokenType::OP_MULTIPLY:
        {
          lexer.eat_peekable(op_token);

          SmartASTNode right = unary_expression();

          SmartASTNode left_multiply = make_node<NodeMultiply>(op_token.token);

          NodeMultiply* raw_left = node_cast<NodeMultiply*>(left_multiply.get());
          // Shift left and right nodes
          raw_left->insert_left(std::move(left));
          raw_left->insert_right(std::move(right));

          left = std::move(left_multiply);

          break;
        }
        case TokenType::OP_DIVIDE:
        {
          lexer.eat_peekable(op_token);

          SmartASTNode right = unary_expression();

          SmartASTNode left_divide = make_node<NodeDivide>(op_token.token);

          NodeDivide* raw_left = node_cast<NodeDivide*>(left_divide.get());
          // Shift left and right nodes
          raw_left->insert_left(std::move(left));
          raw_left->insert_right(std::move(right));

          left = std::move(left_divide);

          break;
        }
        default:
          return left;
        }
      }
    }



    SmartASTNode unary_expression() {
      Lexer::Peekable unary_op = lexer.peek_token(TokenGroup::OPERATOR);

      switch(unary_op.get_type()) {
        case TokenType::OP_LOGICAL_NOT: {
          lexer.eat_peekable(unary_op);

          SmartASTNode expr = unary_expression();

          SmartASTNode node_logical_not = make_node<NodeLogicalNot>(unary_op.token);


          NodeLogicalNot* raw_logical_not = node_cast<NodeLogicalNot*>(node_logical_not.get());
          // Shift left and right nodes
          raw_logical_not->set_expression(std::move(expr));

          return node_logical_not;
        }
        case TokenType::OP_MINUS: {
          lexer.eat_peekable(unary_op);

          SmartASTNode expr = unary_expression();

          SmartASTNode node_unary_minus = make_node<NodeUnaryMinus>(unary_op.token);


          NodeUnaryMinus* raw_unary_minus = node_cast<NodeUnaryMinus*>(node_unary_minus.get());
          // Shift left and right nodes
          raw_unary_minus->set_expression(std::move(expr));

          return node_unary_minus;
        }
        case TokenType::OP_PLUS: {
          lexer.eat_peekable(unary_op);

          SmartASTNode expr = unary_expression();

          SmartASTNode node_unary_plus = make_node<NodeUnaryPlus>(unary_op.token);

          NodeUnaryPlus* raw_unary_plus = node_cast<NodeUnaryPlus*>(node_unary_plus.get());
          // Shift left and right nodes
          raw_unary_plus->set_expression(std::move(expr));

          return node_unary_plus;
        }
        default: {
          return postfix_expression();
        }
      }

    }


    SmartASTNode postfix_expression() {
      SmartASTNode prim_exp = primary_expression();


      // Not using the switch case here as it is easier to use the if-else due to the while loop
      while(1) {
        Lexer::Peekable postfix_sym = lexer.peek_token(TokenGroup::SYMBOL);
        TokenType postfix_t = postfix_sym.get_type();

        // () Function Call
        if(postfix_t == TokenType::SYM_OPEN_P) {
          lexer.eat_peekable(postfix_sym);

          SmartASTNode func_call = make_node<NodeFuncCall>(postfix_sym.token);

          NodeFuncCall* raw_func_call = node_cast<NodeFuncCall*>(func_call.get());

          raw_func_call->set_callee(std::move(prim_exp));


          // Parsing expression arguments and the (arg1, args2) logic
          while(1) {
            Lexer::Peekable postfix_closed_call = lexer.peek_token(TokenGroup::SYMBOL);

            if(postfix_closed_call.get_type() == TokenType::SYM_CLOS_P) {
              lexer.eat_peekable(postfix_closed_call);
              break;
            }

            SmartASTNode expr = assignment_expression(); // Resolve the "Expression Comma" Conflict.

            raw_func_call->add_arg(std::move(expr));

            Lexer::Peekable sym_comma = lexer.peek_token(TokenGroup::SYMBOL);
            if(sym_comma.get_type() == TokenType::SYM_COMMA) {
              lexer.eat_peekable(sym_comma);
              continue;
            }
            else if(sym_comma.get_type() != TokenType::SYM_CLOS_P) {
              std::string err_message = "Error while parsing the function arguments at";
              error_queue.push_back(
                SyntaxError(std::move(err_message))
              );
              break;
            }

          }

          prim_exp = std::move(func_call);

        }
        // Member Access "."
        else if(postfix_t == TokenType::SYM_DOT) {
          lexer.eat_peekable(postfix_sym);

          // MUST BE TokenGroup::ANY DUE TO THE a.while EDGE CASE
          Lexer::Peekable token_id = lexer.peek_token(TokenGroup::ANY);

          if(token_id.get_type() == TokenType::CONST_IDENF) {
            lexer.eat_peekable(token_id);

            SmartASTNode node_id = make_node<NodeId>(token_id.token);
            NodeId* raw_node_id = node_cast<NodeId*>(node_id.get());

            const std::string& id_string = raw_node_id->token.get_val();

            raw_node_id->set_symbol_ref(
              context->insert_if_not_and_get_symbol_offset(id_string)
            );


            SmartASTNode node_member = make_node<NodeGetMember>(token_id.token);
            NodeGetMember* raw_node_member = node_cast<NodeGetMember*>(node_member.get());

            raw_node_member->obj_or_expr = std::move(prim_exp);

            raw_node_member->member_identifier = std::move(node_id);


            prim_exp = std::move(node_member);

          }
          else {
            std::string err_message = "Error while parsing the member access at Expected The ID";

            error_queue.push_back(
              SyntaxError(std::move(err_message))
            );
          }

        }
        // Get (Binary) Subscript "[]"
        else if(postfix_t == TokenType::SYM_OPEN_SQ_B) {
          lexer.eat_peekable(postfix_sym);

          SmartASTNode expr = expression();

          // MUST BE TokenGroup::ANY DUE TO THE a.while EDGE CASE
          Lexer::Peekable closed_square_bracket = lexer.peek_token(TokenGroup::SYMBOL);

          if(closed_square_bracket.get_type() == TokenType::SYM_CLOSE_SQ_B) {
            SmartASTNode node_subscript = make_node<NodeGetSubscript>(closed_square_bracket.token);
            NodeGetSubscript* raw_node_subscript = node_cast<NodeGetSubscript*>(node_subscript.get());

            raw_node_subscript->obj_or_expr = std::move(prim_exp);
            raw_node_subscript->subscript_expr = std::move(expr);

            prim_exp = std::move(node_subscript);

            lexer.eat_peekable(closed_square_bracket);
            continue;

          }
          else {
            std::string err_message = "Error while parsing the subscript access at";

            error_queue.push_back(
              SyntaxError(std::move(err_message))
            );
          }

        }
        else {
          break;
        }

      }

      return prim_exp;

    }


    // Primary Expression
    SmartASTNode primary_expression()
    {
      // TODO: Refactor double-reading of a token O(2n): (peek(n) + get_token(n)): return the current pointer or something
      // NOTE: ANY for now as we need to match for the opening parenthesis, constants, etc.
      Lexer::Peekable p_token = lexer.peek_token(TokenGroup::ANY);

      switch (p_token.get_type())
      {
      case TokenType::CONST_NUM:
      {

        SmartASTNode node_num = make_node<NodeNum>(p_token.token);

        NodeNum* raw_node_num = node_cast<NodeNum*>(node_num.get());

        raw_node_num->set_num(
          // static_cast<int>(

          // NOTE: STRING TO DOUBLE BUT DO NOTE THAT THIS DEPENDS ON THE NUMBER IMPLEMENTION FOR DECL - IT MIGHT ALSO BE LONG DOUBLE AND SIMILAR
          // SEE: https://en.cppreference.com/cpp/string/basic_string/stof
          // TODO: WRITE A MACRO, ISOLATE A FUNCTION FOR PARSING A NUMBER OR SIMILAR
          // TODO: WRITE LOGIC FOR THE NUMBER OVERFLOW. Overflow such as DOUBLE_MAX++;
          std::stod(
            p_token.token.get_val()
          )
          // )
        );



        lexer.eat_peekable(p_token);
        return node_num;
      }
      case TokenType::CONST_IDENF:
      {

        SmartASTNode node_id = make_node<NodeId>(p_token.token);

        NodeId* raw_node_id = node_cast<NodeId*>(node_id.get());

        const std::string& id_string = raw_node_id->token.get_val();

        const size_t var_sym = context->insert_if_not_and_get_symbol_offset(id_string);

        raw_node_id->set_symbol_ref(var_sym);


        /*
        // Name resolution (also called identifier resolution or variable lookup)

        // Terms level/scope/block are interchangable in this context.
        // Terms top/global are synonymous.

        decl d = 1 // d found at the top/global level!

        while (1) { // d not found - move up a level
            decl d1 = 2

            if(1) { // d not found - move up a level
              decl d2 = 3
              lambda(d3) { // d not found - move up a level
                return d3
              }

            }
       }

      */

        BlockFrame* top_level_block_frame = nullptr;

        for(size_t i = block_stack.size(); i > 0; i--) {
            BlockFrame& block_frame =  block_stack[i - 1];

            if(block_frame.block_type != BlockType::TOP_LEVEL) {
                // DURING THE NAME RESOLUTION, HARD STOP IF THE VAR FOUND IN THE SCOPE/BLOCK/LEVEL THAT IS NOT TOP_LEVEL
                // This also resolves the conflict between the global and local variable assignment.
                // See the "Global Assign does not conflict with the local assign" unit test
                if(block_frame.is_var_defined(var_sym)) {
                  break;
                }
            }

            if(block_frame.block_type == BlockType::TOP_LEVEL) {
              top_level_block_frame = &block_frame;
              break;
            }
        }


        if(
          top_level_block_frame != nullptr &&
          top_level_block_frame->is_var_defined(var_sym)
        ) {
          raw_node_id->look_up_type = VarLookUpType::GLOBAL;
        }

        lambda_add_captured_id(node_id);

        lexer.eat_peekable(p_token);
        return node_id;
      }

      case TokenType::SYM_DQUOTE: {
        lexer.eat_peekable(p_token); // Consume opening quote

        SmartASTNode node_str = make_node<NodeString>(p_token.token);

        NodeString* raw_node_str = node_cast<NodeString*>(node_str.get());

        Lexer::Stream& stream = lexer.get_stream();

        std::string str_val;

        char c = stream.read_char();

        while(c != '"' && c != 0) {

          if (c == '\\') {
            stream.source++;
            char next = stream.read_char();
            if(next == 0) {
              c = 0;
              error_queue.push_back(
                SyntaxError("Trailing backslash in string")
              );
              break; // Hard Stop: Null Char reached: Break out of the while loop
            }
            switch (next) {
              /*
                case '\\': {
                  str_val += '\\';
                  break;
                }
                case '"': {
                  str_val += '"';
                  break;
                } 
                case '\'':{
                  str_val += '\'';
                  break;
                }
              */
                case 'n': {
                  str_val += '\n';
                  break;
                } 
                case 't': {
                  str_val += '\t';
                  break;
                }
                default: {
                  str_val += next;
                  break;

                }
            }
          } else {
            str_val += c;
          }

          stream.source++;

          c = stream.read_char();
        }

        if(c != '"') {
          error_queue.push_back(
            SyntaxError("Invalid String at ... Missing the closing quote")
          );

        } else {
          stream.advance(1); // Consume closing quote
        }

        raw_node_str->set_str(std::move(str_val));

        // std::cout << "str_val: " << str_val << std::endl;

        return node_str;

      }

      case TokenType::SYM_OPEN_P:
      {
        // eat '('
        lexer.eat_peekable(p_token);

        SmartASTNode expression_node = expression();

        Lexer::Peekable right = lexer.peek_token(TokenGroup::SYMBOL);

        if (right.get_type() != TokenType::SYM_CLOS_P)
        {
          std::string err_message = "Missing ')'";
          error_queue.push_back(
            SyntaxError(std::move(err_message))
          );
          // std::cout << (right.get_type() == TokenType::NULL_CHAR) << std::endl;
          // NOTE: the default of this switch case eats this token on next iteration at the top level.
        }
        else
        {
          // eat ')'
          lexer.eat_peekable(right);
        }

        return expression_node;
      }
      case TokenType::KEYWORD_TRUE: {
        lexer.eat_peekable(p_token);

        SmartASTNode node_true = make_node<NodeTrue>(p_token.token);

        return node_true;
      }
      case TokenType::KEYWORD_FALSE: {
        lexer.eat_peekable(p_token);

        SmartASTNode node_false = make_node<NodeFalse>(p_token.token);

        return node_false;
      }
      case TokenType::KEYWORD_NULL: {
        lexer.eat_peekable(p_token);

        SmartASTNode node_null = make_node<NodeNull>(p_token.token);

        return node_null;
      }
      case TokenType::SYM_OPEN_B: {
        lexer.eat_peekable(p_token);
        
        SmartASTNode node_expr = make_node<NodeHashTableExpression>(p_token.token);
        NodeHashTableExpression* raw_node_expr = node_cast<NodeHashTableExpression*>(node_expr.get());


        while(1) {
          Lexer::Peekable next_token = lexer.peek_token(TokenGroup::SYMBOL);

          if(next_token.get_type() == TokenType::SYM_CLOSE_B) {
            lexer.eat_peekable(next_token);
            break;
          }

          SmartASTNode key_expr = assignment_expression();

          Lexer::Peekable colon_token = lexer.peek_token(TokenGroup::SYMBOL);

          if(colon_token.get_type() == TokenType::COLON) {
            lexer.eat_peekable(colon_token);

            SmartASTNode value_expr = assignment_expression();

            raw_node_expr->push_key(std::move(key_expr));
            raw_node_expr->push_value(std::move(value_expr));

          } else {
            error_queue.push_back(
              SyntaxError("Error HASH #1")
            );
          }

          Lexer::Peekable closing_token = lexer.peek_token(TokenGroup::SYMBOL);

          if(closing_token.get_type() == TokenType::SYM_COMMA) {
            lexer.eat_peekable(closing_token);
            continue;
          } else if(closing_token.get_type() != TokenType::SYM_CLOSE_B) {
            error_queue.push_back(
              SyntaxError("Error HASH #2")
            );
            break; // while(1)
          }


        }

        return node_expr;

      }
      case TokenType::SYM_OPEN_SQ_B: {
        lexer.eat_peekable(p_token);
        
        SmartASTNode node_expr = make_node<NodeArrayExpression>(p_token.token);
        NodeArrayExpression* raw_node_expr = node_cast<NodeArrayExpression*>(node_expr.get());


        while(1) {
          Lexer::Peekable next_token = lexer.peek_token(TokenGroup::SYMBOL);

          if(next_token.get_type() == TokenType::SYM_CLOSE_SQ_B) {
            lexer.eat_peekable(next_token);
            break;
          }

          SmartASTNode value_expr = assignment_expression();

          raw_node_expr->push_value(std::move(value_expr));

          Lexer::Peekable closing_token = lexer.peek_token(TokenGroup::SYMBOL);

          if(closing_token.get_type() == TokenType::SYM_COMMA) {
            lexer.eat_peekable(closing_token);
            continue;
          } else if(closing_token.get_type() != TokenType::SYM_CLOSE_SQ_B) {
            error_queue.push_back(
              SyntaxError("Error ARRAY EXPR #1")
            );
            break; // while(1)
          }


        }

        return node_expr;

      }
      case TokenType::KEYWORD_LAMBDA: {
          // Consume the LAMBDA keyword
          lexer.eat_peekable(p_token);

            Lexer::Peekable open_cond = lexer.peek_token(TokenGroup::SYMBOL);

            if (open_cond.get_type() == TokenType::SYM_OPEN_P)
            {
              lexer.eat_peekable(open_cond);

              SmartASTNode lambda_node = make_node<NodeLambdaExpression>(open_cond.token);

              NodeLambdaExpression* raw_lambda_node = node_cast<NodeLambdaExpression *>(lambda_node.get());

              raw_lambda_node->name = "lambda_" + ptr_to_string(raw_lambda_node);

              raw_lambda_node->symbol_ref = context->insert_if_not_and_get_symbol_offset(
                raw_lambda_node->name
              );


              BlockFrame block_frame = BlockFrame(BlockType::LAMBDA, raw_lambda_node);
              // Parsing lambda parameters and the (arg1, args2) logic
              while (1)
              {
                Lexer::Peekable postfix_closed_call = lexer.peek_token(TokenGroup::SYMBOL);

                // Finised parsing the function parameters
                if (postfix_closed_call.get_type() == TokenType::SYM_CLOS_P)
                {
                  lexer.eat_peekable(postfix_closed_call);

                  // START: Parsing Lambda Body {}
                  Lexer::Peekable open_block = lexer.peek_token(TokenGroup::SYMBOL);

                  if (open_block.get_type() == TokenType::SYM_OPEN_B)
                  {
                    lexer.eat_peekable(open_block);




                    block_stack.push_back(std::move(block_frame));

                    SmartASTNode recursive_node_block = parse_block(true);

                    block_stack.pop_back(); // Pop off


                    NodeBlock *raw_recursive_node_block = node_cast<NodeBlock *>(recursive_node_block.get());


                    // START: MERGE THE CHILD CAPTURED WITH THE PARENT CAPTURED
                    BlockFrame* parent_lambda_block_frame = nullptr;

                    assert(block_stack.size() != 0); // Will never be zero thanks to BlockType::TOP_LEVEL

                    // Find the parent lambda
                    // The child node is already safely excluded with the "block_stack.pop_back()" above.
                    for(size_t i = block_stack.size(); i > 0; i--) {
                      BlockFrame& block_frame = block_stack[i - 1];
                      // The first parent lambda found wins!
                      if(block_frame.block_type == BlockType::LAMBDA) {
                        assert(block_frame.node != nullptr);
                        parent_lambda_block_frame = &block_frame;
                        break;
                      }
                    }

                    // Parent Lambda Found!
                    // This is required because a child lambda of a parent lambda can use a variable that the parent lambda doesn't use.
                    if(parent_lambda_block_frame != nullptr) {
                      merge_capture(parent_lambda_block_frame, lambda_node);
                    }
                    // END: MERGE THE CHILD CAPTURED WITH THE PARENT CAPTURED


                    raw_lambda_node->set_body(
                      std::move(raw_recursive_node_block->body)
                    );

                    Lexer::Peekable close_block = lexer.peek_token(TokenGroup::SYMBOL);

                    if (close_block.get_type() == TokenType::SYM_CLOSE_B)
                    {
                      lexer.eat_peekable(close_block);
                      // NOTE: FuncDef Node Block appended only when there are no Lexical/Syntax Errors!
                      return lambda_node;
                    }
                    else
                    {
                      std::string err_message = "Expected '}' at the end of input for " + std::string("'") + open_block.get_val() + "'" + " at LINE: " + std::to_string(open_block.get_line()) + " Column: " + std::to_string(open_block.get_col());

                      error_queue.push_back(
                          SyntaxError(
                              std::move(err_message)));
                    }
                  }
                  else
                  {
                    std::string err_message = "The Lambda keyword missing body";

                    error_queue.push_back(
                        SyntaxError(
                            std::move(err_message)));
                  }
                  // END: Parsing Lambda Body {}

                  break;
                }

                Lexer::Peekable param_name = lexer.peek_token(TokenGroup::IDENF);

                if(param_name.get_type() != TokenType::CONST_IDENF) {
                  error_queue.push_back(
                    SyntaxError(
                      "Expected Identifer for a lambda parameter at"
                    )
                  );
                } else {

                  lexer.eat_peekable(param_name);

                  SmartASTNode param_id = make_node_id(param_name.token, VarLookUpType::LOCAL);

                  NodeId* raw_node_id = node_cast<NodeId*>(param_id.get());

                  block_frame.insert_var(raw_node_id->symbol_ref);

                  raw_lambda_node->add_param(std::move(param_id));
                }

                Lexer::Peekable sym_comma = lexer.peek_token(TokenGroup::SYMBOL);
                if (sym_comma.get_type() == TokenType::SYM_COMMA)
                {

                  lexer.eat_peekable(sym_comma);
                  continue;
                }
                else if (sym_comma.get_type() != TokenType::SYM_CLOS_P)
                {
                  std::string err_message = "Error while parsing the lambda parameters at";
                  error_queue.push_back(
                      SyntaxError(std::move(err_message)));
                  break;
                }
              }
            }
            else
            {
              std::string err_message = "Error while parsing the lambda parameters at";
              error_queue.push_back(
                  SyntaxError(std::move(err_message)));
            }

          return make_node<ASTNode>(NodeType::INVALID, p_token.token);

        }
      default: {

          // NOTE: eat the peekable token by swapping the end stream
          // Eat the invalid token
          lexer.eat_peekable(p_token);

          if (p_token.get_type() == TokenType::NULL_CHAR)
          {
            std::string err_message = "Terminated: Unexpected null character at LINE: "
                + std::to_string(p_token.get_line())
                + " Column: " + std::to_string(p_token.get_col());
            error_queue.push_back(
              SyntaxError(
                  std::move(err_message)));
          }
          else if(p_token.get_type() == TokenType::SYM_CLOSE_B) {
            std::string err_message = "Unmatched: '" + p_token.get_val()
                + "' at LINE: " + std::to_string(p_token.get_line()) 
                + " Column: " + std::to_string(p_token.get_col());
            error_queue.push_back(
              SyntaxError(
                  std::move(err_message)));
          }
          else
          {
            std::string err_message = "Invalid token: " + p_token.get_val()
                + " at LINE: " + std::to_string(p_token.get_line()) 
                + " Column: " + std::to_string(p_token.get_col());
            error_queue.push_back(
              SyntaxError(
                  std::move(err_message)));
          }

          // throw "1";
          return make_node<ASTNode>(NodeType::INVALID, p_token.token);
        }
      }

    }


    SmartASTNode copy_node_id(const SmartASTNode& node_id) {
        assert(
          node_id.get()->node_type == NodeType::CONST_ID // MUST BE A NODEID
        );

        VarLookUpType look_up_type = node_cast<NodeId*>(node_id.get())->look_up_type;

        SmartASTNode copied_node_id = make_node<NodeId>(node_id.get()->token);

        NodeId* raw_node_id = node_cast<NodeId*>(copied_node_id.get());

        raw_node_id->look_up_type = look_up_type;

        const std::string& id_string = raw_node_id->token.get_val();

        raw_node_id->set_symbol_ref(
          context->insert_if_not_and_get_symbol_offset(id_string)
        );

        return copied_node_id;
    }

    SmartASTNode make_node_id(const LexAnalysis::Token& token, VarLookUpType look_up_type) {

      assert(
        token.get_type() == TokenType::CONST_IDENF
      );

      SmartASTNode node_id = make_node<NodeId>(token);

      NodeId* raw_node_id = node_cast<NodeId*>(node_id.get());

      raw_node_id->look_up_type = look_up_type;

      const std::string& id_string = raw_node_id->token.get_val();

      raw_node_id->set_symbol_ref(
          context->insert_if_not_and_get_symbol_offset(id_string)
      );

      return node_id;

    }

    void lambda_add_captured_id(const SmartASTNode& node_id) {
          assert(block_stack.size() != 0); // Will never be zero thanks to BlockType::TOP_LEVEL

          NodeLambdaExpression* node_lambda = nullptr;

          BlockFrame* lambda_block_frame = nullptr;
          size_t i = 0;

          // Find the first lambda defined
          for(i = block_stack.size(); i > 0; i--) {
              lambda_block_frame = &block_stack[i - 1];
              // The first parent lambda found wins!
              if(lambda_block_frame->block_type == BlockType::LAMBDA) {
                assert(lambda_block_frame->node != nullptr);
                node_lambda = node_cast<NodeLambdaExpression*>(lambda_block_frame->node);
                break;
              }
          }

          // Lambda Block Found!
          if(node_lambda != nullptr) {

            assert(
              lambda_block_frame != nullptr
            );

            // Since node_id must be moved - create/copy another NodeId for the lambda capture
            SmartASTNode l_node_id = copy_node_id(node_id);

            NodeId* l_raw_node_id = node_cast<NodeId*>(l_node_id.get());


            // std::cout << "START LOOKING FROM: " << i  << " " << block_stack.size() << std::endl;

            assert(i != 0);

            bool is_captureable = false;
            // Walking up the block frame
            // Consume the current lambda block (up to that point) (with i - 1) to continue walking up the block scope tree
            for(size_t find_i = i - 1; find_i > 0; find_i--) {
              BlockFrame& block_frame = block_stack[find_i - 1];

              assert(&block_frame != lambda_block_frame); // MUST SKIP THE CURRENT BLOCK SCOPE

              if(block_frame.is_var_defined(l_raw_node_id->symbol_ref)) {
                // Global Variables are not "captureable" because there is the optimized lookup for the top/global level variables - determined at compile time
                // So, there is no such thing as capturing a global variable for a lambda
                // This is a very clear optimization to eliminate the overhead of the name resolution wherever we can.
                is_captureable = block_frame.block_type != BlockType::TOP_LEVEL;
                break; // First Defined in the outer scope wins
              }
            }


            /*
            // The rule is "capture in a lambda if defined in the first outside scope found" THAT IS NOT THE GLOBAL/TOP LEVEL.
            // Since there is no need to capture global/top variables due to the global lookup determined at compile time.

            func func1() {
              decl c = 1

              lambda(a) {
                lambda (b) {
                  return lambda() {
                     return c // DEFINED AT decl c = 1. 
                  }
                }
              }
            }
            // The only problem with this is the following:
            See, the problem with that optimization is that if we're in a different file, we still gotta capture what's at the global level of that file. Because otherwise, if we look it up by the levels, it's a whole different problem. I think the entire file needs to be wrapped in a namespace so that or in a function so that that call doesn't treat it like a global variable lookup, because it's going to be a different file.
            But that's a different problem for another day. I'm just, looking at all the possible outcomes.
            */

            if(
               !lambda_block_frame->is_var_defined(l_raw_node_id->symbol_ref) &&
               is_captureable
            ) {
              node_lambda->add_captured(std::move(l_node_id));
            }

          }

    }

      // Merge captured with the parent lambda
      void merge_capture(BlockFrame* parent_lambda_block, const SmartASTNode& child) {

        assert(
          child.get()->node_type == NodeType::LAMBDA &&
          parent_lambda_block->node != nullptr &&
          parent_lambda_block->block_type == BlockType::LAMBDA
        );

        size_t i = block_stack.size();
        // Walking up the block frame
        // Consume the current lambda block to continue walking up the block scope tree
        for(; i > 0; i--) {
            BlockFrame& block_frame = block_stack[i - 1];

            if(parent_lambda_block == &block_frame) {
              break;
            }
        }


        NodeLambdaExpression* parent_lambda = node_cast<NodeLambdaExpression*>(parent_lambda_block->node);

        NodeLambdaExpression* child_lambda = node_cast<NodeLambdaExpression*>(child.get());

        ListType* child_captured = child_lambda->captured.get();

        // std::cout << "WALKED UP: " << i << std::endl;

        for(auto start = child_captured->begin(); start != child_captured->end(); start++) {

          assert(
            start->get()->node_type == NodeType::CONST_ID
          );

          NodeId* node_id = node_cast<NodeId*>(start->get());

          assert(
            node_id->look_up_type == VarLookUpType::LOCAL
          );


          assert(i != 0);

          bool is_captureable = false;
          // Walking up the block frame
          // Consume the current lambda block (up to that point) (with i - 1) to continue walking up the block scope tree
          for(size_t find_i = i - 1; find_i > 0; find_i--) {
            BlockFrame& block_frame = block_stack[find_i - 1];

            assert(&block_frame != parent_lambda_block); // MUST SKIP THE CURRENT BLOCK SCOPE

            if(block_frame.is_var_defined(node_id->symbol_ref)) {
              // Global Variables are not "captureable" because there is the optimized lookup for the top/global level variables - determined at compile time
              // So, there is no such thing as capturing a global variable for a lambda
              // This is a very clear optimization to eliminate the overhead of the name resolution wherever we can.
              is_captureable = block_frame.block_type != BlockType::TOP_LEVEL;
              break; // First Defined in the outer scope wins!
            }
          }

          if(
            !parent_lambda_block->is_var_defined(node_id->symbol_ref) &&
            is_captureable
          ) {

            SmartASTNode node_id_to_capture = make_node_id(
                                                node_id->token,
                                                node_id->look_up_type);

            parent_lambda->add_captured(
              std::move(node_id_to_capture)
            );

          }

        }



      }

  };

} // namespace AstParser

#endif
