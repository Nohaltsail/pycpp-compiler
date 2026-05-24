#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class SemanticError : public std::runtime_error {
  public:
    explicit SemanticError(const std::string& msg) : std::runtime_error(msg) {}
};

struct Symbol {
    std::string name;
    Type type;
    std::shared_ptr<GenericType> genericType;
    bool isFunction;
    bool isClass;
    bool isObject;
    std::string objectClassName;
    std::vector<Type> paramTypes;
    std::vector<std::shared_ptr<GenericType>> paramGenericTypes;
    std::vector<std::string> paramNames;
    Type returnType;
    std::shared_ptr<GenericType> returnGenericType;
    bool isAsync;
    bool hasVarArgs;
    bool hasKwArgs;
    Type varArgsElementType;
    Type kwArgsValueType;

    Symbol()
        : name(""),
          type(Type::UNKNOWN),
          genericType(nullptr),
          isFunction(false),
          isClass(false),
          isObject(false),
          objectClassName(""),
          returnType(Type::UNKNOWN),
          returnGenericType(nullptr),
          isAsync(false),
          hasVarArgs(false),
          hasKwArgs(false),
          varArgsElementType(Type::UNKNOWN),
          kwArgsValueType(Type::UNKNOWN) {}

    Symbol(std::string n, Type t, bool isFunc = false, bool isCls = false, bool isObj = false,
           std::shared_ptr<GenericType> gt = nullptr, std::string className = "")
        : name(std::move(n)),
          type(t),
          genericType(gt),
          isFunction(isFunc),
          isClass(isCls),
          isObject(isObj),
          objectClassName(std::move(className)),
          returnType(Type::UNKNOWN),
          returnGenericType(nullptr),
          isAsync(false),
          hasVarArgs(false),
          hasKwArgs(false),
          varArgsElementType(Type::UNKNOWN),
          kwArgsValueType(Type::UNKNOWN) {}
};

class SemanticAnalyzer {
  public:
    void analyze(const std::shared_ptr<Program>& program);

  private:
    std::vector<std::unordered_map<std::string, Symbol>> scopes;
    std::unordered_set<std::string> importedBuiltinModules;
    std::unordered_map<std::string, std::string> builtinAliasToModule;
    std::unordered_map<std::string, std::shared_ptr<ClassDef>> classTable;
    std::unordered_map<std::string, std::shared_ptr<FunctionDef>> functionTable;
    Type currentReturnType = Type::VOID;
    std::shared_ptr<GenericType> currentReturnGenericType = nullptr;
    bool currentFunctionIsAsync = false;
    bool currentFunctionHasYield = false;
    Type currentYieldElementType = Type::UNKNOWN;
    bool analyzingAwaitOperand = false;
    int loopDepth = 0; // 跟踪循环嵌套深度
    std::vector<size_t> functionScopeIndices;
    std::vector<std::unordered_set<std::string>> globalDirectiveStack;
    std::vector<std::unordered_set<std::string>> nonlocalDirectiveStack;
    std::vector<std::unordered_set<std::string>> localDirectiveStack;

    void enterScope();
    void exitScope();
    void declare(const Symbol& sym);
    Symbol* declareInScope(const Symbol& sym, size_t scopeIndex);
    Symbol* lookup(const std::string& name);
    Symbol* lookupInScopeRange(const std::string& name, size_t start, size_t endInclusive);
    Symbol* lookupVariableWithDirectives(const std::string& name);
    Symbol* lookupAssignmentTarget(const std::string& name, bool* forceGlobal, bool* forceLocal,
                                   bool* forceNonlocal, size_t* nonlocalScopeIndex);
    bool eraseSymbolInScope(size_t scopeIndex, const std::string& name);
    bool eraseVariableWithDirectives(const std::string& name);

    void analyzeClass(const std::shared_ptr<ClassDef>& cls);
    void analyzeFunction(const std::shared_ptr<FunctionDef>& func,
                         const std::string& className = "");
    void analyzeStmt(const StmtPtr& stmt);
    Type analyzeExpr(const ExprPtr& expr);
    std::shared_ptr<GenericType> inferExprGenericType(const ExprPtr& expr);
    std::string resolveBuiltinModuleName(const std::string& symbol) const;
    bool isObject(const ExprPtr& expr);
    std::string inferObjectClassName(const ExprPtr& expr);
};

#endif
