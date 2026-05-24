#ifndef AST_H
#define AST_H

#include <memory>
#include <string>
#include <vector>

enum class Type { INT, FLOAT, BOOL, STRING, VOID, LIST, TUPLE, SET, DICT, NONE, OPTIONAL, UNKNOWN };

enum class AccessLevel { PUBLIC, PROTECTED, PRIVATE };

// 泛型类型表示（用于容器类型）
struct GenericType {
    Type baseType;              // 基础类型：LIST, TUPLE, SET, DICT, OPTIONAL
    std::vector<Type> typeArgs; // 元素类型（如 list 的 [INT]，dict 的 [STR, INT]，Optional[int] 的 [INT]）
    std::vector<std::shared_ptr<GenericType>>
        nestedTypeArgs; // 嵌套泛型类型，与 typeArgs 对齐

    GenericType(Type base, std::vector<Type> args = {},
                std::vector<std::shared_ptr<GenericType>> nestedArgs = {})
        : baseType(base), typeArgs(std::move(args)), nestedTypeArgs(std::move(nestedArgs)) {
        if (nestedTypeArgs.size() < typeArgs.size()) {
            nestedTypeArgs.resize(typeArgs.size(), nullptr);
        }
    }
};

inline std::string typeToString(Type t) {
    switch (t) {
        case Type::INT:
            return "int";
        case Type::FLOAT:
            return "float";
        case Type::BOOL:
            return "bool";
        case Type::STRING:
            return "str";
        case Type::VOID:
            return "void";
        case Type::LIST:
            return "list";
        case Type::TUPLE:
            return "tuple";
        case Type::SET:
            return "set";
        case Type::DICT:
            return "dict";
        case Type::NONE:
            return "None";
        case Type::OPTIONAL:
            return "Optional";
        default:
            return "unknown";
    }
}

inline Type stringToType(const std::string& s) {
    if (s == "int")
        return Type::INT;
    if (s == "float")
        return Type::FLOAT;
    if (s == "bool")
        return Type::BOOL;
    if (s == "str")
        return Type::STRING;
    if (s == "void")
        return Type::VOID;
    if (s == "list")
        return Type::LIST;
    if (s == "tuple")
        return Type::TUPLE;
    if (s == "set")
        return Type::SET;
    if (s == "dict")
        return Type::DICT;
    if (s == "None")
        return Type::NONE;
    if (s == "Optional")
        return Type::OPTIONAL;
    return Type::UNKNOWN;
}

// 前向声明
struct ASTNode;
struct Expr;
struct Stmt;
struct FunctionDef;
struct ClassDef;

using ASTNodePtr = std::shared_ptr<ASTNode>;
using ExprPtr = std::shared_ptr<Expr>;
using StmtPtr = std::shared_ptr<Stmt>;

struct ASTNode {
    virtual ~ASTNode() = default;
};

struct Expr : ASTNode {
    Type exprType = Type::UNKNOWN;
};

struct Stmt : ASTNode {};

// 表达式节点
struct IntLiteral : Expr {
    int value;
    explicit IntLiteral(int v) : value(v) {
        exprType = Type::INT;
    }
};

struct FloatLiteral : Expr {
    float value;
    explicit FloatLiteral(float v) : value(v) {
        exprType = Type::FLOAT;
    }
};

struct BoolLiteral : Expr {
    bool value;
    explicit BoolLiteral(bool v) : value(v) {
        exprType = Type::BOOL;
    }
};

struct StringLiteral : Expr {
    std::string value;
    explicit StringLiteral(std::string v) : value(std::move(v)) {
        exprType = Type::STRING;
    }
};

struct VariableExpr : Expr {
    std::string name;
    explicit VariableExpr(std::string n) : name(std::move(n)) {}
};

struct BinaryOpExpr : Expr {
    std::string op;
    ExprPtr left;
    ExprPtr right;
    BinaryOpExpr(std::string o, ExprPtr l, ExprPtr r)
        : op(std::move(o)), left(std::move(l)), right(std::move(r)) {}
};

struct UnaryOpExpr : Expr {
    std::string op;
    ExprPtr operand;
    UnaryOpExpr(std::string o, ExprPtr e) : op(std::move(o)), operand(std::move(e)) {}
};

struct LambdaExpr : Expr {
    std::vector<std::string> params;
    std::vector<Type> paramTypes;
    std::vector<std::shared_ptr<GenericType>> paramGenericTypes;
    ExprPtr body;
    Type returnType;
    LambdaExpr(std::vector<std::string> p, ExprPtr b)
        : params(std::move(p)), body(std::move(b)), returnType(Type::UNKNOWN) {}
};

struct CallExpr : Expr {
    std::string funcName;
    std::vector<ExprPtr> args;
    std::vector<std::pair<std::string, ExprPtr>> keywordArgs;
    CallExpr(std::string name, std::vector<ExprPtr> a,
             std::vector<std::pair<std::string, ExprPtr>> kw = {})
        : funcName(std::move(name)), args(std::move(a)), keywordArgs(std::move(kw)) {}
};

struct ListLiteral : Expr {
    std::vector<ExprPtr> elements;
    Type elementType;
    explicit ListLiteral(std::vector<ExprPtr> elems, Type elemType = Type::UNKNOWN)
        : elements(std::move(elems)), elementType(elemType) {
        exprType = Type::LIST;
    }
};

struct TupleLiteral : Expr {
    std::vector<ExprPtr> elements;
    std::vector<Type> elementTypes;
    explicit TupleLiteral(std::vector<ExprPtr> elems, std::vector<Type> elemTypes = {})
        : elements(std::move(elems)), elementTypes(std::move(elemTypes)) {
        exprType = Type::TUPLE;
    }
};

struct SetLiteral : Expr {
    std::vector<ExprPtr> elements;
    Type elementType;
    explicit SetLiteral(std::vector<ExprPtr> elems, Type elemType = Type::UNKNOWN)
        : elements(std::move(elems)), elementType(elemType) {
        exprType = Type::SET;
    }
};

struct DictLiteral : Expr {
    std::vector<ExprPtr> keys;
    std::vector<ExprPtr> values;
    Type keyType;
    Type valueType;
    explicit DictLiteral(std::vector<ExprPtr> k, std::vector<ExprPtr> v, Type kType = Type::UNKNOWN,
                         Type vType = Type::UNKNOWN)
        : keys(std::move(k)), values(std::move(v)), keyType(kType), valueType(vType) {
        exprType = Type::DICT;
    }
};

struct IndexExpr : Expr {
    ExprPtr target;
    ExprPtr index;
    IndexExpr(ExprPtr t, ExprPtr i) : target(std::move(t)), index(std::move(i)) {}
};

struct SliceExpr : Expr {
    ExprPtr target;
    ExprPtr start;
    ExprPtr stop;
    ExprPtr step;
    SliceExpr(ExprPtr t, ExprPtr s = nullptr, ExprPtr st = nullptr, ExprPtr step = nullptr)
        : target(std::move(t)), start(std::move(s)), stop(std::move(st)), step(std::move(step)) {}
};

struct MethodCallExpr : Expr {
    ExprPtr target;
    std::string methodName;
    std::vector<ExprPtr> args;
    Type elementType;
    Type optionalElementType;
    std::shared_ptr<GenericType> jsonValueGenericType;
    bool isClassCall;
    MethodCallExpr(ExprPtr tgt, std::string name, std::vector<ExprPtr> a = {})
        : target(std::move(tgt)),
          methodName(std::move(name)),
          args(std::move(a)),
          elementType(Type::STRING),
          optionalElementType(Type::UNKNOWN),
          jsonValueGenericType(nullptr),
          isClassCall(false) {}
};

struct RangeExpr : Expr {
    ExprPtr start;
    ExprPtr end;
    ExprPtr step;
    RangeExpr(ExprPtr s, ExprPtr e, ExprPtr st = nullptr)
        : start(std::move(s)), end(std::move(e)), step(std::move(st)) {
        exprType = Type::LIST;
    }
};

struct EnumerateExpr : Expr {
    ExprPtr iterable;
    EnumerateExpr(ExprPtr it) : iterable(std::move(it)) {
        exprType = Type::LIST;
    }
};

// 语句节点
struct BlockStmt : Stmt {
    std::vector<StmtPtr> statements;
    explicit BlockStmt(std::vector<StmtPtr> stmts = {}) : statements(std::move(stmts)) {}
};

struct VarDeclStmt : Stmt {
    std::string name;
    Type varType;
    std::shared_ptr<GenericType> genericType; // 泛型类型（如 Optional[int]）
    ExprPtr initializer;
    VarDeclStmt(std::string n, Type t, ExprPtr init, std::shared_ptr<GenericType> gt = nullptr)
        : name(std::move(n)), varType(t), genericType(gt), initializer(std::move(init)) {}
};

struct AssignStmt : Stmt {
    std::string name;
    ExprPtr value;
    bool isPropertySetter;
    std::string propertySetterName;
    AssignStmt(std::string n, ExprPtr v)
        : name(std::move(n)),
          value(std::move(v)),
          isPropertySetter(false),
          propertySetterName("") {}
};

struct IfStmt : Stmt {
    ExprPtr condition;
    StmtPtr thenBranch;
    StmtPtr elseBranch;
    IfStmt(ExprPtr cond, StmtPtr thenB, StmtPtr elseB)
        : condition(std::move(cond)), thenBranch(std::move(thenB)), elseBranch(std::move(elseB)) {}
};

struct WhileStmt : Stmt {
    ExprPtr condition;
    StmtPtr body;
    WhileStmt(ExprPtr cond, StmtPtr b) : condition(std::move(cond)), body(std::move(b)) {}
};

struct ReturnStmt : Stmt {
    ExprPtr value;
    explicit ReturnStmt(ExprPtr v = nullptr) : value(std::move(v)) {}
};

struct ExprStmt : Stmt {
    ExprPtr expr;
    explicit ExprStmt(ExprPtr e) : expr(std::move(e)) {}
};

struct PrintStmt : Stmt {
    ExprPtr value;
    explicit PrintStmt(ExprPtr v) : value(std::move(v)) {}
};

struct ForLoopStmt : Stmt {
    std::vector<std::string> varNames; // 支持多变量解包（如 enumerate）
    ExprPtr iterable;
    StmtPtr body;
    ForLoopStmt(std::vector<std::string> names, ExprPtr it, StmtPtr b)
        : varNames(std::move(names)), iterable(std::move(it)), body(std::move(b)) {}
};

struct TryExceptStmt : Stmt {
    StmtPtr tryBody;
    std::string exceptionType;
    std::string exceptionVar;
    StmtPtr exceptBody;
    StmtPtr finallyBody;
    TryExceptStmt(StmtPtr tryB, std::string excType = "", std::string excVar = "",
                  StmtPtr exceptB = nullptr, StmtPtr finallyB = nullptr)
        : tryBody(std::move(tryB)),
          exceptionType(std::move(excType)),
          exceptionVar(std::move(excVar)),
          exceptBody(std::move(exceptB)),
          finallyBody(std::move(finallyB)) {}
};

struct WithStmt : Stmt {
    ExprPtr contextExpr;
    std::string alias;
    StmtPtr body;
    WithStmt(ExprPtr context, std::string asName, StmtPtr stmtBody)
        : contextExpr(std::move(context)), alias(std::move(asName)), body(std::move(stmtBody)) {}
};

struct RaiseStmt : Stmt {
    ExprPtr exception;
    explicit RaiseStmt(ExprPtr e) : exception(std::move(e)) {}
};

struct AssertStmt : Stmt {
    ExprPtr condition;
    ExprPtr message;
    AssertStmt(ExprPtr cond, ExprPtr msg = nullptr)
        : condition(std::move(cond)), message(std::move(msg)) {}
};

struct GlobalStmt : Stmt {
    std::vector<std::string> names;
    explicit GlobalStmt(std::vector<std::string> n) : names(std::move(n)) {}
};

struct NonlocalStmt : Stmt {
    std::vector<std::string> names;
    explicit NonlocalStmt(std::vector<std::string> n) : names(std::move(n)) {}
};

// 扩展语句：强制名称绑定到当前函数作用域
struct LocalStmt : Stmt {
    std::vector<std::string> names;
    explicit LocalStmt(std::vector<std::string> n) : names(std::move(n)) {}
};

struct DelStmt : Stmt {
    std::vector<std::string> names;
    explicit DelStmt(std::vector<std::string> n) : names(std::move(n)) {}
};

struct YieldStmt : Stmt {
    ExprPtr value;
    explicit YieldStmt(ExprPtr v) : value(std::move(v)) {}
};

struct PassStmt : Stmt {
    PassStmt() = default;
};

struct BreakStmt : Stmt {
    BreakStmt() = default;
};

struct ContinueStmt : Stmt {
    ContinueStmt() = default;
};

struct NestedFunctionDefStmt : Stmt {
    std::shared_ptr<FunctionDef> function;
    explicit NestedFunctionDefStmt(std::shared_ptr<FunctionDef> f) : function(std::move(f)) {}
};

// 函数参数
struct Param {
    std::string name;
    Type paramType;
    std::shared_ptr<GenericType> genericType; // 泛型类型（如 Optional[int]）
    AccessLevel accessLevel;
    bool isVarArgs;
    bool isKwArgs;
    Param(std::string n, Type t, AccessLevel acc = AccessLevel::PUBLIC,
          std::shared_ptr<GenericType> gt = nullptr, bool varArgs = false, bool kwArgs = false)
        : name(std::move(n)),
          paramType(t),
          genericType(gt),
          accessLevel(acc),
          isVarArgs(varArgs),
          isKwArgs(kwArgs) {}
};

// 导入语句
struct ImportItem {
    std::string name;
    std::string alias;
    ImportItem(std::string n, std::string a = "") : name(std::move(n)), alias(std::move(a)) {}
};

enum class ImportType {
    SIMPLE,     // import module
    FROM_ITEMS, // from module import a, b, c
    FROM_STAR   // from module import *
};

struct ImportDecl {
    ImportType type;
    std::string module;
    std::vector<ImportItem> items;
    ImportDecl(ImportType t, std::string mod, std::vector<ImportItem> it = {})
        : type(t), module(std::move(mod)), items(std::move(it)) {}
};

// 函数定义
struct FunctionDef : ASTNode {
    std::string name;
    std::vector<Param> params;
    Type returnType;
    std::shared_ptr<GenericType> returnGenericType;
    bool isAsync;
    bool isGenerator;
    Type yieldElementType;
    StmtPtr body;
    bool isStatic; // 类方法标记
    bool isClassMethod;
    std::vector<std::string> decorators;
    FunctionDef(std::string n, std::vector<Param> p, Type r, StmtPtr b, bool stat = false,
                bool classMethod = false, std::vector<std::string> decos = {},
                std::shared_ptr<GenericType> retGt = nullptr)
        : name(std::move(n)),
          params(std::move(p)),
          returnType(r),
          returnGenericType(std::move(retGt)),
          isAsync(false),
          isGenerator(false),
          yieldElementType(Type::UNKNOWN),
          body(std::move(b)),
          isStatic(stat),
          isClassMethod(classMethod),
          decorators(std::move(decos)) {}
};

// 程序根节点
struct Program : ASTNode {
    std::vector<ImportDecl> imports;
    std::vector<std::shared_ptr<FunctionDef>> functions;
    std::vector<std::shared_ptr<ClassDef>> classes;
    Program(std::vector<ImportDecl> imps = {}, std::vector<std::shared_ptr<FunctionDef>> funcs = {},
            std::vector<std::shared_ptr<ClassDef>> cls = {})
        : imports(std::move(imps)), functions(std::move(funcs)), classes(std::move(cls)) {}
};

// 类和对象支持
struct ClassDef : ASTNode {
    std::string name;
    std::string baseClass; // 父类名称（继承）
    std::vector<Param> attributes;
    std::vector<std::shared_ptr<FunctionDef>> methods;
    ClassDef(std::string n, std::string base, std::vector<Param> attrs,
             std::vector<std::shared_ptr<FunctionDef>> meths)
        : name(std::move(n)),
          baseClass(std::move(base)),
          attributes(std::move(attrs)),
          methods(std::move(meths)) {}
};

struct NewExpr : Expr {
    std::string className;
    std::vector<ExprPtr> args;
    NewExpr(std::string cn, std::vector<ExprPtr> a = {})
        : className(std::move(cn)), args(std::move(a)) {
        exprType = Type::UNKNOWN;
    }
};

struct MemberAccessExpr : Expr {
    ExprPtr object;
    std::string member;
    bool isPropertyAccess;
    MemberAccessExpr(ExprPtr obj, std::string mem)
        : object(std::move(obj)), member(std::move(mem)), isPropertyAccess(false) {
        exprType = Type::UNKNOWN;
    }
};

// 列表推导式：[expr for var in iterable]
struct ListComprehensionExpr : Expr {
    std::string varName; // 循环变量名
    ExprPtr iterable;    // 可迭代对象表达式（列表、range 等）
    ExprPtr outputExpr;  // 每个元素的输出表达式
    Type elementType;
    ListComprehensionExpr(std::string var, ExprPtr iter, ExprPtr output)
        : varName(std::move(var)),
          iterable(std::move(iter)),
          outputExpr(std::move(output)),
          elementType(Type::UNKNOWN) {
        exprType = Type::LIST;
    }
};

// 字典推导式：{key_expr: value_expr for var in iterable}
struct DictComprehensionExpr : Expr {
    std::string varName; // 循环变量名
    ExprPtr iterable;    // 可迭代对象表达式
    ExprPtr keyExpr;     // 每个元素的键表达式
    ExprPtr valueExpr;   // 每个元素的值表达式
    Type keyType;
    Type valueType;
    DictComprehensionExpr(std::string var, ExprPtr iter, ExprPtr key, ExprPtr value)
        : varName(std::move(var)),
          iterable(std::move(iter)),
          keyExpr(std::move(key)),
          valueExpr(std::move(value)),
          keyType(Type::UNKNOWN),
          valueType(Type::UNKNOWN) {
        exprType = Type::DICT;
    }
};

#endif
