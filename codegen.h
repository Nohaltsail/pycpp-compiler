#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"

#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>

class CodeGenerator {
  public:
    std::string generate(const std::shared_ptr<Program>& program);

  private:
    std::stringstream header;
    std::stringstream body;
    int indentLevel = 0;
    int tempVarCounter = 0;
    bool currentFunctionIsGenerator = false;
    std::string currentGeneratorVarName;
    std::vector<std::unordered_map<std::string, Type>> varScopes;
    std::unordered_map<std::string, std::shared_ptr<FunctionDef>> functionTable;
    std::unordered_map<std::string, std::vector<Param>> ctorParamTable;
    std::unordered_map<std::string, std::vector<std::string>> lambdaParamTable;
    std::unordered_map<std::string, std::string> builtinAliasToModule;
    std::unordered_map<std::string, Type> globalVars;
    std::vector<std::unordered_set<std::string>> globalDirectiveStack;
    std::vector<std::unordered_set<std::string>> nonlocalDirectiveStack;
    std::vector<std::unordered_set<std::string>> localDirectiveStack;

    void emitHeader(const std::string& line);
    void emit(const std::string& line);
    std::string indent();
    bool isVarDeclared(const std::string& name);
    bool isVarDeclaredInCurrentScope(const std::string& name);
    void declareVar(const std::string& name, Type type);
    void enterVarScope();
    void exitVarScope();

    void genProgram(const std::shared_ptr<Program>& program);
    void genClass(const std::shared_ptr<ClassDef>& cls);
    void genFunction(const std::shared_ptr<FunctionDef>& func, const std::string& className = "");
    void genStmt(const StmtPtr& stmt);
    void genIfChain(const std::shared_ptr<IfStmt>& ifStmt);
    void genExpr(const ExprPtr& expr);
    std::string genExprStr(const ExprPtr& expr);

    std::string typeToCpp(Type t);
    std::string escapeString(const std::string& s);
    std::string containerTypeToCpp(Type baseType, const std::vector<Type>& typeArgs);
    std::string genericTypeToCpp(const std::shared_ptr<GenericType>& genericType);
    std::string paramTypeToCpp(const Param& param);
    std::string functionReturnTypeToCpp(const std::shared_ptr<FunctionDef>& func);
    std::string resolveBuiltinModuleName(const std::string& symbol) const;
};

#endif
