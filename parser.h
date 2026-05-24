#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "lexer.h"

#include <stdexcept>
#include <vector>

class ParseError : public std::runtime_error {
  public:
    explicit ParseError(const std::string& msg) : std::runtime_error(msg) {}
};

class Parser {
  public:
    explicit Parser(std::vector<Token> tokens);
    std::shared_ptr<Program> parse();

  private:
    std::vector<Token> tokens;
    size_t pos;

    Token& peek(size_t offset = 0);
    Token& current();
    Token advance();
    bool check(TokenType type);
    bool match(TokenType type);
    bool match(std::initializer_list<TokenType> types);
    Token expect(TokenType type, const std::string& msg);
    void consumeNewlines();
    std::vector<std::string> parseDecorators();

    std::shared_ptr<Program> parseProgram();
    ImportDecl parseImport();
    std::shared_ptr<FunctionDef> parseFunctionDef(bool inClassContext = false);
    std::shared_ptr<ClassDef> parseClassDef();
    Param parseParam();
    Type parseTypeAnnotation();
    std::shared_ptr<GenericType> parseGenericType();

    StmtPtr parseStatement();
    StmtPtr parseBlock();
    StmtPtr parseNestedFunctionDefStatement();
    StmtPtr parseVarDecl();
    StmtPtr parseIfStatement();
    StmtPtr parseForStatement();
    StmtPtr parseWhileStatement();
    StmtPtr parseTryStatement();
    StmtPtr parseWithStatement();
    StmtPtr parseAssertStatement();
    StmtPtr parseGlobalStatement();
    StmtPtr parseNonlocalStatement();
    StmtPtr parseLocalStatement();
    StmtPtr parseDelStatement();
    StmtPtr parseReturnStatement();
    StmtPtr parseYieldStatement();
    StmtPtr parseRaiseStatement();
    StmtPtr parsePrintStatement();
    StmtPtr parsePassStatement();
    StmtPtr parseBreakStatement();
    StmtPtr parseContinueStatement();
    StmtPtr parseExpressionStatement();
    StmtPtr parseAssignmentOrExpr();

    ExprPtr parseExpression();
    ExprPtr parseLambdaExpression();
    ExprPtr parseOr();
    ExprPtr parseAnd();
    ExprPtr parseEquality();
    ExprPtr parseComparison();
    ExprPtr parseBitOr();
    ExprPtr parseTerm();
    ExprPtr parseFactor();
    ExprPtr parseUnary();
    ExprPtr parsePower();
    ExprPtr parsePrimary();
    ExprPtr parseCall();
};

#endif
