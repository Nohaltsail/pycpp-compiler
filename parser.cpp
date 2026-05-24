#include "parser.h"

#include <iomanip>
#include <iostream>

Parser::Parser(std::vector<Token> tokens) : tokens(std::move(tokens)), pos(0) {}

Token& Parser::peek(size_t offset) {
    size_t idx = pos + offset;
    if (idx >= tokens.size())
        return tokens.back();
    return tokens[idx];
}

Token& Parser::current() {
    return peek(0);
}

Token Parser::advance() {
    if (pos >= tokens.size())
        return tokens.back();
    return tokens[pos++];
}

bool Parser::check(TokenType type) {
    return current().type == type;
}

bool Parser::match(TokenType type) {
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}

bool Parser::match(std::initializer_list<TokenType> types) {
    for (auto type : types) {
        if (match(type))
            return true;
    }
    return false;
}

Token Parser::expect(TokenType type, const std::string& msg) {
    if (!check(type)) {
        throw ParseError(msg + " at line " + std::to_string(current().line) + ", got " +
                         tokenTypeToString(current().type));
    }
    return advance();
}

void Parser::consumeNewlines() {
    while (match(TokenType::NEWLINE)) {
    }
}

std::vector<std::string> Parser::parseDecorators() {
    std::vector<std::string> decorators;
    while (match(TokenType::AT)) {
        Token nameTok = expect(TokenType::IDENTIFIER, "Expected decorator name after '@'");
        std::string decorator = nameTok.text;
        if (match(TokenType::DOT)) {
            Token attrTok =
                expect(TokenType::IDENTIFIER, "Expected attribute name after '.' in decorator");
            decorator += "." + attrTok.text;
        }
        if (check(TokenType::LPAREN)) {
            throw ParseError("Decorator arguments are not supported at line " +
                             std::to_string(current().line));
        }
        decorators.push_back(decorator);
        expect(TokenType::NEWLINE, "Expected newline after decorator");
    }
    return decorators;
}

std::shared_ptr<Program> Parser::parse() {
    return parseProgram();
}

std::shared_ptr<Program> Parser::parseProgram() {
    consumeNewlines();
    std::vector<ImportDecl> imports;
    while (check(TokenType::IMPORT) || check(TokenType::FROM)) {
        imports.push_back(parseImport());
        consumeNewlines();
    }
    std::vector<std::shared_ptr<FunctionDef>> funcs;
    std::vector<std::shared_ptr<ClassDef>> classes;
    while (!check(TokenType::END)) {
        consumeNewlines();
        if (check(TokenType::END))
            break;
        if (check(TokenType::CLASS)) {
            classes.push_back(parseClassDef());
        } else {
            funcs.push_back(parseFunctionDef(false));
        }
        consumeNewlines();
    }
    return std::make_shared<Program>(imports, funcs, classes);
}

ImportDecl Parser::parseImport() {
    if (match(TokenType::IMPORT)) {
        // 简单导入：import module [as alias]
        Token moduleTok = expect(TokenType::IDENTIFIER, "Expected module name after 'import'");
        std::string alias;
        if (match(TokenType::AS)) {
            Token aliasTok = expect(TokenType::IDENTIFIER, "Expected alias name after 'as'");
            alias = aliasTok.text;
        }
        return ImportDecl(ImportType::SIMPLE, moduleTok.text, {ImportItem(moduleTok.text, alias)});
    } else if (match(TokenType::FROM)) {
        // From 导入：from module import item1, item2, ... [as alias]
        Token moduleTok = expect(TokenType::IDENTIFIER, "Expected module name after 'from'");
        expect(TokenType::IMPORT, "Expected 'import' after module name");

        if (match(TokenType::STAR)) {
            // from module import *
            return ImportDecl(ImportType::FROM_STAR, moduleTok.text);
        } else {
            // from module import item1, item2, ...
            std::vector<ImportItem> items;
            Token itemTok = expect(TokenType::IDENTIFIER, "Expected item name after 'import'");
            std::string alias;
            if (match(TokenType::AS)) {
                Token aliasTok = expect(TokenType::IDENTIFIER, "Expected alias name after 'as'");
                alias = aliasTok.text;
            }
            items.push_back(ImportItem(itemTok.text, alias));

            while (match(TokenType::COMMA)) {
                itemTok = expect(TokenType::IDENTIFIER, "Expected item name after ','");
                alias = "";
                if (match(TokenType::AS)) {
                    Token aliasTok =
                        expect(TokenType::IDENTIFIER, "Expected alias name after 'as'");
                    alias = aliasTok.text;
                }
                items.push_back(ImportItem(itemTok.text, alias));
            }

            return ImportDecl(ImportType::FROM_ITEMS, moduleTok.text, items);
        }
    }

    throw ParseError("Expected 'import' or 'from' at line " + std::to_string(current().line));
}

std::shared_ptr<FunctionDef> Parser::parseFunctionDef(bool inClassContext) {
    std::vector<std::string> decorators = parseDecorators();
    bool sawStaticKeyword = match(TokenType::STATIC);
    bool sawAsyncKeyword = match(TokenType::ASYNC);
    if (sawStaticKeyword && !inClassContext) {
        throw ParseError("'static def' is only allowed inside class bodies at line " +
                         std::to_string(current().line));
    }
    if (sawAsyncKeyword && sawStaticKeyword && !inClassContext) {
        throw ParseError("'static async def' is only allowed inside class bodies at line " +
                         std::to_string(current().line));
    }

    expect(TokenType::DEF, "Expected 'def'");
    Token nameTok = expect(TokenType::IDENTIFIER, "Expected function name");
    expect(TokenType::LPAREN, "Expected '(' after function name");

    std::vector<Param> params;
    if (!check(TokenType::RPAREN)) {
        params.push_back(parseParam());
        while (match(TokenType::COMMA)) {
            params.push_back(parseParam());
        }
    }

    bool seenVarArgs = false;
    bool seenKwArgs = false;
    for (const auto& p : params) {
        if (p.isKwArgs) {
            if (seenKwArgs) {
                throw ParseError("Only one '**kwargs' parameter is allowed at line " +
                                 std::to_string(current().line));
            }
            seenKwArgs = true;
        } else if (p.isVarArgs) {
            if (seenVarArgs) {
                throw ParseError("Only one '*args' parameter is allowed at line " +
                                 std::to_string(current().line));
            }
            if (seenKwArgs) {
                throw ParseError("'*args' must appear before '**kwargs' at line " +
                                 std::to_string(current().line));
            }
            seenVarArgs = true;
        } else {
            if (seenVarArgs || seenKwArgs) {
                throw ParseError("Regular parameters must appear before '*args/**kwargs' at line " +
                                 std::to_string(current().line));
            }
        }
    }

    expect(TokenType::RPAREN, "Expected ')' after parameters");

    Type retType = Type::VOID;
    std::shared_ptr<GenericType> retGenericType = nullptr;
    if (match(TokenType::ARROW)) {
        if (check(TokenType::TYPE_OPTIONAL) || check(TokenType::TYPE_LIST) ||
            check(TokenType::TYPE_TUPLE) || check(TokenType::TYPE_SET) ||
            check(TokenType::TYPE_DICT)) {
            if (peek(1).type == TokenType::LBRACKET) {
                retGenericType = parseGenericType();
                retType = retGenericType->baseType;
            } else {
                retType = parseTypeAnnotation();
            }
        } else {
            retType = parseTypeAnnotation();
        }
    }

    expect(TokenType::COLON, "Expected ':' after function signature");
    expect(TokenType::NEWLINE, "Expected newline after ':'");
    expect(TokenType::INDENT, "Expected indented block");

    StmtPtr body = parseBlock();
    bool isStatic = sawStaticKeyword;
    bool isClassMethod = false;
    for (const auto& decorator : decorators) {
        if (decorator == "staticmethod") {
            if (!inClassContext) {
                throw ParseError("'@staticmethod' is only allowed on class methods at line " +
                                 std::to_string(current().line));
            }
            isStatic = true;
        } else if (decorator == "classmethod") {
            if (!inClassContext) {
                throw ParseError("'@classmethod' is only allowed on class methods at line " +
                                 std::to_string(current().line));
            }
            isStatic = true;
            isClassMethod = true;
        } else if (decorator == "property") {
            if (!inClassContext) {
                throw ParseError("'@property' is only allowed on class methods at line " +
                                 std::to_string(current().line));
            }
        }
    }
    auto fn = std::make_shared<FunctionDef>(nameTok.text, params, retType, body, isStatic,
                                            isClassMethod, decorators, retGenericType);
    fn->isAsync = sawAsyncKeyword;
    return fn;
}

std::shared_ptr<ClassDef> Parser::parseClassDef() {
    expect(TokenType::CLASS, "Expected 'class'");
    Token nameTok = expect(TokenType::IDENTIFIER, "Expected class name");

    // 解析继承：class Child(Parent):
    std::string baseClass = "";
    if (match(TokenType::LPAREN)) {
        Token parentTok = expect(TokenType::IDENTIFIER, "Expected parent class name");
        baseClass = parentTok.text;
        expect(TokenType::RPAREN, "Expected ')' after parent class name");
    }

    expect(TokenType::COLON, "Expected ':' after class name");
    expect(TokenType::NEWLINE, "Expected newline after ':'");
    expect(TokenType::INDENT, "Expected indented block");

    std::vector<Param> attributes;
    std::vector<std::shared_ptr<FunctionDef>> methods;

    while (!check(TokenType::DEDENT) && !check(TokenType::END)) {
        consumeNewlines();
        if (check(TokenType::DEDENT) || check(TokenType::END))
            break;

        if (check(TokenType::DEF) || check(TokenType::STATIC) || check(TokenType::ASYNC) ||
            check(TokenType::AT)) {
            auto method = parseFunctionDef(true);
            methods.push_back(method);
        } else if (check(TokenType::IDENTIFIER)) {
            Token attrNameTok = advance();
            Type attrType = Type::UNKNOWN;
            std::shared_ptr<GenericType> attrGenericType = nullptr;
            if (match(TokenType::COLON)) {
                if (check(TokenType::TYPE_OPTIONAL) || check(TokenType::TYPE_LIST) ||
                    check(TokenType::TYPE_TUPLE) || check(TokenType::TYPE_SET) ||
                    check(TokenType::TYPE_DICT)) {
                    if (peek(1).type == TokenType::LBRACKET) {
                        attrGenericType = parseGenericType();
                        attrType = attrGenericType->baseType;
                    } else if (check(TokenType::TYPE_INT) || check(TokenType::TYPE_FLOAT) ||
                               check(TokenType::TYPE_BOOL) || check(TokenType::TYPE_STRING) ||
                               check(TokenType::TYPE_VOID) || check(TokenType::TYPE_LIST) ||
                               check(TokenType::TYPE_TUPLE) || check(TokenType::TYPE_SET) ||
                               check(TokenType::TYPE_DICT) || check(TokenType::TYPE_OPTIONAL)) {
                        attrType = parseTypeAnnotation();
                    }
                } else if (check(TokenType::TYPE_INT) || check(TokenType::TYPE_FLOAT) ||
                           check(TokenType::TYPE_BOOL) || check(TokenType::TYPE_STRING) ||
                           check(TokenType::TYPE_VOID)) {
                    attrType = parseTypeAnnotation();
                }
            }
            // 允许没有初始值的属性（将在 __init__ 中设置）
            ExprPtr init = nullptr;
            if (match(TokenType::ASSIGN)) {
                init = parseExpression();
            }

            // 根据属性名前缀确定访问级别
            AccessLevel accessLevel = AccessLevel::PUBLIC;
            const std::string& attrName = attrNameTok.text;
            if (attrName.length() >= 2 && attrName[0] == '_' && attrName[1] == '_') {
                accessLevel = AccessLevel::PRIVATE;
            } else if (attrName.length() >= 1 && attrName[0] == '_') {
                accessLevel = AccessLevel::PROTECTED;
            }

            attributes.push_back(Param(attrNameTok.text, attrType, accessLevel, attrGenericType));
        } else {
            throw ParseError("Expected method or attribute in class body at line " +
                             std::to_string(current().line));
        }
        consumeNewlines();
    }

    if (check(TokenType::DEDENT)) {
        advance();
    }

    return std::make_shared<ClassDef>(nameTok.text, baseClass, attributes, methods);
}

Param Parser::parseParam() {
    bool isVarArgs = false;
    bool isKwArgs = false;
    if (match(TokenType::STAR)) {
        if (match(TokenType::STAR)) {
            isKwArgs = true;
        } else {
            isVarArgs = true;
        }
    }

    Token nameTok = expect(TokenType::IDENTIFIER, "Expected parameter name");
    Type t = Type::UNKNOWN;
    std::shared_ptr<GenericType> gt = nullptr;

    if (match(TokenType::COLON)) {
        if (check(TokenType::TYPE_OPTIONAL) || check(TokenType::TYPE_LIST) ||
            check(TokenType::TYPE_TUPLE) || check(TokenType::TYPE_SET) ||
            check(TokenType::TYPE_DICT)) {
            if (peek(1).type == TokenType::LBRACKET) {
                gt = parseGenericType();
                t = gt->baseType;
            } else {
                t = parseTypeAnnotation();
            }
        } else {
            t = parseTypeAnnotation();
        }
    }
    return Param(nameTok.text, t, AccessLevel::PUBLIC, gt, isVarArgs, isKwArgs);
}

Type Parser::parseTypeAnnotation() {
    if (match(TokenType::TYPE_INT))
        return Type::INT;
    if (match(TokenType::TYPE_FLOAT))
        return Type::FLOAT;
    if (match(TokenType::TYPE_BOOL))
        return Type::BOOL;
    if (match(TokenType::TYPE_STRING))
        return Type::STRING;
    if (match(TokenType::TYPE_VOID))
        return Type::VOID;

    if (match(TokenType::TYPE_LIST)) {
        return Type::LIST;
    }
    if (match(TokenType::TYPE_TUPLE)) {
        return Type::TUPLE;
    }
    if (match(TokenType::TYPE_SET)) {
        return Type::SET;
    }
    if (match(TokenType::TYPE_DICT)) {
        return Type::DICT;
    }
    if (match(TokenType::TYPE_OPTIONAL)) {
        return Type::OPTIONAL;
    }

    throw ParseError("Expected type annotation at line " + std::to_string(current().line));
}

std::shared_ptr<GenericType> Parser::parseGenericType() {
    Type baseType;
    std::vector<Type> typeArgs;
    std::vector<std::shared_ptr<GenericType>> nestedTypeArgs;

    if (match(TokenType::TYPE_OPTIONAL)) {
        baseType = Type::OPTIONAL;
    } else if (match(TokenType::TYPE_LIST)) {
        baseType = Type::LIST;
    } else if (match(TokenType::TYPE_TUPLE)) {
        baseType = Type::TUPLE;
    } else if (match(TokenType::TYPE_SET)) {
        baseType = Type::SET;
    } else if (match(TokenType::TYPE_DICT)) {
        baseType = Type::DICT;
    } else {
        return nullptr;
    }

    expect(TokenType::LBRACKET, "Expected '[' after generic type name");

    auto parseTypeArg = [&]() {
        std::shared_ptr<GenericType> nested = nullptr;
        Type argType;
        if ((check(TokenType::TYPE_OPTIONAL) || check(TokenType::TYPE_LIST) ||
             check(TokenType::TYPE_TUPLE) || check(TokenType::TYPE_SET) ||
             check(TokenType::TYPE_DICT)) &&
            peek(1).type == TokenType::LBRACKET) {
            nested = parseGenericType();
            argType = nested->baseType;
        } else {
            argType = parseTypeAnnotation();
        }
        typeArgs.push_back(argType);
        nestedTypeArgs.push_back(nested);
    };

    parseTypeArg();

    while (match(TokenType::COMMA)) {
        parseTypeArg();
    }

    expect(TokenType::RBRACKET, "Expected ']' after type arguments");

    size_t expectedArgCount = 0;
    if (baseType == Type::DICT) {
        expectedArgCount = 2;
    } else if (baseType == Type::LIST || baseType == Type::TUPLE || baseType == Type::SET ||
               baseType == Type::OPTIONAL) {
        expectedArgCount = 1;
    }

    if (expectedArgCount != 0 && typeArgs.size() != expectedArgCount) {
        throw ParseError("Generic type '" + typeToString(baseType) + "' expects " +
                         std::to_string(expectedArgCount) + " type argument(s), got " +
                         std::to_string(typeArgs.size()) + " at line " +
                         std::to_string(current().line));
    }

    return std::make_shared<GenericType>(baseType, typeArgs, nestedTypeArgs);
}

StmtPtr Parser::parseBlock() {
    std::vector<StmtPtr> stmts;
    while (!check(TokenType::DEDENT) && !check(TokenType::END)) {
        consumeNewlines();
        if (check(TokenType::DEDENT) || check(TokenType::END))
            break;
        stmts.push_back(parseStatement());
        consumeNewlines();
    }
    if (check(TokenType::DEDENT)) {
        advance(); // consume DEDENT
    }
    return std::make_shared<BlockStmt>(stmts);
}

StmtPtr Parser::parseStatement() {
    if (check(TokenType::DEF) || check(TokenType::ASYNC))
        return parseNestedFunctionDefStatement();
    if (check(TokenType::IF))
        return parseIfStatement();
    if (check(TokenType::FOR))
        return parseForStatement();
    if (check(TokenType::WHILE))
        return parseWhileStatement();
    if (check(TokenType::TRY))
        return parseTryStatement();
    if (check(TokenType::WITH))
        return parseWithStatement();
    if (check(TokenType::ASSERT))
        return parseAssertStatement();
    if (check(TokenType::GLOBAL))
        return parseGlobalStatement();
    if (check(TokenType::NONLOCAL))
        return parseNonlocalStatement();
    if (check(TokenType::LOCAL))
        return parseLocalStatement();
    if (check(TokenType::DEL))
        return parseDelStatement();
    if (check(TokenType::RETURN))
        return parseReturnStatement();
    if (check(TokenType::YIELD))
        return parseYieldStatement();
    if (check(TokenType::RAISE))
        return parseRaiseStatement();
    if (check(TokenType::PRINT))
        return parsePrintStatement();
    if (check(TokenType::PASS))
        return parsePassStatement();
    if (check(TokenType::BREAK))
        return parseBreakStatement();
    if (check(TokenType::CONTINUE))
        return parseContinueStatement();
    if (check(TokenType::IDENTIFIER))
        return parseAssignmentOrExpr();

    throw ParseError("Unexpected token in statement: " + tokenTypeToString(current().type) +
                     " at line " + std::to_string(current().line));
}

StmtPtr Parser::parseNestedFunctionDefStatement() {
    auto nested = parseFunctionDef(false);
    return std::make_shared<NestedFunctionDefStmt>(nested);
}

StmtPtr Parser::parseIfStatement() {
    advance(); // consume 'if'
    ExprPtr cond = parseExpression();
    expect(TokenType::COLON, "Expected ':' after if condition");
    expect(TokenType::NEWLINE, "Expected newline after ':'");
    expect(TokenType::INDENT, "Expected indented block after if");
    StmtPtr thenBranch = parseBlock();

    consumeNewlines();

    StmtPtr elseBranch = nullptr;
    StmtPtr lastElif = nullptr;

    // 处理 elif 和 else
    while (match(TokenType::ELIF)) {
        ExprPtr elifCond = parseExpression();
        expect(TokenType::COLON, "Expected ':' after elif condition");
        expect(TokenType::NEWLINE, "Expected newline after ':'");
        expect(TokenType::INDENT, "Expected indented block after elif");
        StmtPtr elifThen = parseBlock();

        consumeNewlines();

        StmtPtr newElif = std::make_shared<IfStmt>(elifCond, elifThen, nullptr);
        if (lastElif) {
            auto lastElifStmt = std::dynamic_pointer_cast<IfStmt>(lastElif);
            lastElifStmt->elseBranch = newElif;
        } else {
            elseBranch = newElif;
        }
        lastElif = newElif;
    }

    if (match(TokenType::ELSE)) {
        expect(TokenType::COLON, "Expected ':' after else");
        expect(TokenType::NEWLINE, "Expected newline after ':'");
        expect(TokenType::INDENT, "Expected indented block after else");
        StmtPtr elseBlock = parseBlock();

        if (lastElif) {
            auto lastElifStmt = std::dynamic_pointer_cast<IfStmt>(lastElif);
            lastElifStmt->elseBranch = elseBlock;
        } else {
            elseBranch = elseBlock;
        }
    }

    return std::make_shared<IfStmt>(cond, thenBranch, elseBranch);
}

StmtPtr Parser::parseWhileStatement() {
    advance(); // consume 'while'
    ExprPtr cond = parseExpression();
    expect(TokenType::COLON, "Expected ':' after while condition");
    expect(TokenType::NEWLINE, "Expected newline after ':'");
    expect(TokenType::INDENT, "Expected indented block after while");
    StmtPtr body = parseBlock();
    return std::make_shared<WhileStmt>(cond, body);
}

StmtPtr Parser::parseTryStatement() {
    advance(); // consume 'try'
    expect(TokenType::COLON, "Expected ':' after try");
    expect(TokenType::NEWLINE, "Expected newline after ':'");
    expect(TokenType::INDENT, "Expected indented block after try");
    StmtPtr tryBody = parseBlock();

    consumeNewlines();

    std::string exceptionType;
    std::string exceptionVar;
    StmtPtr exceptBody = nullptr;
    StmtPtr finallyBody = nullptr;

    if (match(TokenType::EXCEPT)) {
        if (!check(TokenType::COLON)) {
            Token excTypeTok =
                expect(TokenType::IDENTIFIER, "Expected exception type after 'except'");
            exceptionType = excTypeTok.text;
            if (match(TokenType::AS)) {
                Token excVarTok =
                    expect(TokenType::IDENTIFIER, "Expected exception variable after 'as'");
                exceptionVar = excVarTok.text;
            }
        }

        if (exceptionVar.empty()) {
            exceptionVar = "__pycpp_exc";
        }

        expect(TokenType::COLON, "Expected ':' after except clause");
        expect(TokenType::NEWLINE, "Expected newline after except clause");
        expect(TokenType::INDENT, "Expected indented block after except clause");
        exceptBody = parseBlock();
        consumeNewlines();
    }

    if (match(TokenType::FINALLY)) {
        expect(TokenType::COLON, "Expected ':' after finally");
        expect(TokenType::NEWLINE, "Expected newline after finally");
        expect(TokenType::INDENT, "Expected indented block after finally");
        finallyBody = parseBlock();
    }

    if (!exceptBody && !finallyBody) {
        throw ParseError("Expected 'except' or 'finally' after try block at line " +
                         std::to_string(current().line));
    }

    return std::make_shared<TryExceptStmt>(tryBody, exceptionType, exceptionVar, exceptBody,
                                           finallyBody);
}

StmtPtr Parser::parseWithStatement() {
    advance(); // consume 'with'
    ExprPtr contextExpr = parseExpression();
    std::string alias;
    if (match(TokenType::AS)) {
        Token aliasTok =
            expect(TokenType::IDENTIFIER, "Expected identifier after 'as' in with statement");
        alias = aliasTok.text;
    }
    expect(TokenType::COLON, "Expected ':' after with statement");
    expect(TokenType::NEWLINE, "Expected newline after ':'");
    expect(TokenType::INDENT, "Expected indented block after with statement");
    StmtPtr body = parseBlock();
    return std::make_shared<WithStmt>(contextExpr, alias, body);
}

StmtPtr Parser::parseAssertStatement() {
    advance(); // consume 'assert'
    ExprPtr condition = parseExpression();
    ExprPtr message = nullptr;
    if (match(TokenType::COMMA)) {
        message = parseExpression();
    }
    return std::make_shared<AssertStmt>(condition, message);
}

StmtPtr Parser::parseGlobalStatement() {
    advance(); // consume 'global'
    std::vector<std::string> names;
    Token first = expect(TokenType::IDENTIFIER, "Expected identifier after 'global'");
    names.push_back(first.text);
    while (match(TokenType::COMMA)) {
        Token next =
            expect(TokenType::IDENTIFIER, "Expected identifier after ',' in global statement");
        names.push_back(next.text);
    }
    return std::make_shared<GlobalStmt>(names);
}

StmtPtr Parser::parseNonlocalStatement() {
    advance(); // consume 'nonlocal'
    std::vector<std::string> names;
    Token first = expect(TokenType::IDENTIFIER, "Expected identifier after 'nonlocal'");
    names.push_back(first.text);
    while (match(TokenType::COMMA)) {
        Token next =
            expect(TokenType::IDENTIFIER, "Expected identifier after ',' in nonlocal statement");
        names.push_back(next.text);
    }
    return std::make_shared<NonlocalStmt>(names);
}

StmtPtr Parser::parseLocalStatement() {
    advance(); // consume 'local'
    std::vector<std::string> names;
    Token first = expect(TokenType::IDENTIFIER, "Expected identifier after 'local'");
    names.push_back(first.text);
    while (match(TokenType::COMMA)) {
        Token next =
            expect(TokenType::IDENTIFIER, "Expected identifier after ',' in local statement");
        names.push_back(next.text);
    }
    return std::make_shared<LocalStmt>(names);
}

StmtPtr Parser::parseDelStatement() {
    advance(); // consume 'del'
    std::vector<std::string> names;
    Token first = expect(TokenType::IDENTIFIER, "Expected identifier after 'del'");
    names.push_back(first.text);
    while (match(TokenType::COMMA)) {
        Token next =
            expect(TokenType::IDENTIFIER, "Expected identifier after ',' in del statement");
        names.push_back(next.text);
    }
    return std::make_shared<DelStmt>(names);
}

StmtPtr Parser::parseForStatement() {
    advance(); // consume 'for'

    std::vector<std::string> varNames;
    Token firstVarTok = expect(TokenType::IDENTIFIER, "Expected variable name after 'for'");
    varNames.push_back(firstVarTok.text);

    while (match(TokenType::COMMA)) {
        Token varTok = expect(TokenType::IDENTIFIER, "Expected variable name after ','");
        varNames.push_back(varTok.text);
    }

    expect(TokenType::IN, "Expected 'in' after for variable");
    ExprPtr iterable = parseExpression();
    expect(TokenType::COLON, "Expected ':' after for iterable");
    expect(TokenType::NEWLINE, "Expected newline after ':'");
    expect(TokenType::INDENT, "Expected indented block after for");
    StmtPtr body = parseBlock();
    return std::make_shared<ForLoopStmt>(varNames, iterable, body);
}

StmtPtr Parser::parseReturnStatement() {
    advance(); // consume 'return'
    ExprPtr value = nullptr;
    if (!check(TokenType::NEWLINE) && !check(TokenType::DEDENT) && !check(TokenType::END)) {
        value = parseExpression();
    }
    return std::make_shared<ReturnStmt>(value);
}

StmtPtr Parser::parseYieldStatement() {
    advance(); // consume 'yield'
    ExprPtr value = nullptr;
    if (!check(TokenType::NEWLINE) && !check(TokenType::DEDENT) && !check(TokenType::END)) {
        value = parseExpression();
    }
    if (!value) {
        throw ParseError("'yield' requires a value at line " + std::to_string(current().line));
    }
    return std::make_shared<YieldStmt>(value);
}

StmtPtr Parser::parseRaiseStatement() {
    advance(); // consume 'raise'
    ExprPtr value = nullptr;
    if (!check(TokenType::NEWLINE) && !check(TokenType::DEDENT) && !check(TokenType::END)) {
        value = parseExpression();
    }
    return std::make_shared<RaiseStmt>(value);
}

StmtPtr Parser::parsePrintStatement() {
    advance(); // consume 'print'
    expect(TokenType::LPAREN, "Expected '(' after print");
    ExprPtr value = parseExpression();
    expect(TokenType::RPAREN, "Expected ')' after print argument");
    return std::make_shared<PrintStmt>(value);
}

StmtPtr Parser::parsePassStatement() {
    advance();
    return std::make_shared<PassStmt>();
}

StmtPtr Parser::parseBreakStatement() {
    advance();
    return std::make_shared<BreakStmt>();
}

StmtPtr Parser::parseContinueStatement() {
    advance();
    return std::make_shared<ContinueStmt>();
}

StmtPtr Parser::parseAssignmentOrExpr() {
    Token nameTok = advance();
    auto makeAugmentedAssign = [&](const std::string& op) -> StmtPtr {
        ExprPtr rhs = parseExpression();
        ExprPtr lhs = std::make_shared<VariableExpr>(nameTok.text);
        ExprPtr value = std::make_shared<BinaryOpExpr>(op, lhs, rhs);
        return std::make_shared<AssignStmt>(nameTok.text, value);
    };

    if (match(TokenType::PLUS_ASSIGN))
        return makeAugmentedAssign("+");
    if (match(TokenType::MINUS_ASSIGN))
        return makeAugmentedAssign("-");
    if (match(TokenType::STAR_ASSIGN))
        return makeAugmentedAssign("*");
    if (match(TokenType::SLASH_ASSIGN))
        return makeAugmentedAssign("/");
    if (match(TokenType::FLOOR_DIV_ASSIGN))
        return makeAugmentedAssign("//");
    if (match(TokenType::PERCENT_ASSIGN))
        return makeAugmentedAssign("%");
    if (match(TokenType::POWER_ASSIGN))
        return makeAugmentedAssign("**");
    if (match(TokenType::PIPE_ASSIGN))
        return makeAugmentedAssign("|");

    if (match(TokenType::COLON)) {
        Type t = Type::UNKNOWN;
        std::shared_ptr<GenericType> gt = nullptr;

        if (check(TokenType::TYPE_OPTIONAL) || check(TokenType::TYPE_LIST) ||
            check(TokenType::TYPE_TUPLE) || check(TokenType::TYPE_SET) ||
            check(TokenType::TYPE_DICT)) {
            if (peek(1).type == TokenType::LBRACKET) {
                gt = parseGenericType();
                t = gt->baseType;
            } else {
                t = parseTypeAnnotation();
            }
        } else if (check(TokenType::TYPE_INT) || check(TokenType::TYPE_FLOAT) ||
                   check(TokenType::TYPE_BOOL) || check(TokenType::TYPE_STRING) ||
                   check(TokenType::TYPE_VOID)) {
            t = parseTypeAnnotation();
        }

        expect(TokenType::ASSIGN, "Expected '=' in variable declaration");
        ExprPtr init = parseExpression();
        return std::make_shared<VarDeclStmt>(nameTok.text, t, init, gt);
    } else if (match(TokenType::ASSIGN)) {
        ExprPtr value = parseExpression();
        return std::make_shared<AssignStmt>(nameTok.text, value);
    } else if (match(TokenType::DOT)) {
        pos--;
        pos--;
        ExprPtr expr = parseExpression();
        if (match(TokenType::ASSIGN)) {
            ExprPtr value = parseExpression();
            if (auto memberAccess = std::dynamic_pointer_cast<MemberAccessExpr>(expr)) {
                if (auto var = std::dynamic_pointer_cast<VariableExpr>(memberAccess->object)) {
                    return std::make_shared<AssignStmt>(var->name + "." + memberAccess->member,
                                                        value);
                }
            }
            throw ParseError("Invalid assignment target at line " + std::to_string(current().line));
        }
        return std::make_shared<ExprStmt>(expr);
    } else {
        pos--;
        ExprPtr expr = parseExpression();
        return std::make_shared<ExprStmt>(expr);
    }
}

StmtPtr Parser::parseExpressionStatement() {
    ExprPtr expr = parseExpression();
    return std::make_shared<ExprStmt>(expr);
}

ExprPtr Parser::parseExpression() {
    if (check(TokenType::LAMBDA)) {
        return parseLambdaExpression();
    }
    return parseOr();
}

ExprPtr Parser::parseLambdaExpression() {
    expect(TokenType::LAMBDA, "Expected 'lambda'");
    std::vector<std::string> params;
    std::vector<Type> paramTypes;
    std::vector<std::shared_ptr<GenericType>> paramGenericTypes;

    auto isTypeToken = [&](TokenType t) {
        return t == TokenType::TYPE_INT || t == TokenType::TYPE_FLOAT ||
               t == TokenType::TYPE_BOOL || t == TokenType::TYPE_STRING ||
               t == TokenType::TYPE_VOID || t == TokenType::TYPE_LIST ||
               t == TokenType::TYPE_TUPLE || t == TokenType::TYPE_SET ||
               t == TokenType::TYPE_DICT || t == TokenType::TYPE_OPTIONAL;
    };

    if (!check(TokenType::COLON)) {
        Token paramTok = expect(TokenType::IDENTIFIER, "Expected lambda parameter name");
        params.push_back(paramTok.text);
        if (check(TokenType::COLON) && isTypeToken(peek(1).type)) {
            advance();
            if ((check(TokenType::TYPE_OPTIONAL) || check(TokenType::TYPE_LIST) ||
                 check(TokenType::TYPE_TUPLE) || check(TokenType::TYPE_SET) ||
                 check(TokenType::TYPE_DICT)) &&
                peek(1).type == TokenType::LBRACKET) {
                auto gt = parseGenericType();
                paramTypes.push_back(gt->baseType);
                paramGenericTypes.push_back(gt);
            } else {
                paramTypes.push_back(parseTypeAnnotation());
                paramGenericTypes.push_back(nullptr);
            }
        } else {
            paramTypes.push_back(Type::UNKNOWN);
            paramGenericTypes.push_back(nullptr);
        }
        while (match(TokenType::COMMA)) {
            paramTok = expect(TokenType::IDENTIFIER, "Expected lambda parameter name after ','");
            params.push_back(paramTok.text);
            if (check(TokenType::COLON) && isTypeToken(peek(1).type)) {
                advance();
                if ((check(TokenType::TYPE_OPTIONAL) || check(TokenType::TYPE_LIST) ||
                     check(TokenType::TYPE_TUPLE) || check(TokenType::TYPE_SET) ||
                     check(TokenType::TYPE_DICT)) &&
                    peek(1).type == TokenType::LBRACKET) {
                    auto gt = parseGenericType();
                    paramTypes.push_back(gt->baseType);
                    paramGenericTypes.push_back(gt);
                } else {
                    paramTypes.push_back(parseTypeAnnotation());
                    paramGenericTypes.push_back(nullptr);
                }
            } else {
                paramTypes.push_back(Type::UNKNOWN);
                paramGenericTypes.push_back(nullptr);
            }
        }
    }
    expect(TokenType::COLON, "Expected ':' in lambda expression");
    ExprPtr bodyExpr = parseExpression();
    auto lambdaExpr = std::make_shared<LambdaExpr>(params, bodyExpr);
    lambdaExpr->paramTypes = paramTypes;
    lambdaExpr->paramGenericTypes = paramGenericTypes;
    return lambdaExpr;
}

ExprPtr Parser::parseOr() {
    ExprPtr left = parseAnd();
    while (match(TokenType::OR)) {
        Token op = tokens[pos - 1];
        ExprPtr right = parseAnd();
        left = std::make_shared<BinaryOpExpr>(op.text, left, right);
    }
    return left;
}

ExprPtr Parser::parseAnd() {
    ExprPtr left = parseEquality();
    while (match(TokenType::AND)) {
        Token op = tokens[pos - 1];
        ExprPtr right = parseEquality();
        left = std::make_shared<BinaryOpExpr>(op.text, left, right);
    }
    return left;
}

ExprPtr Parser::parseEquality() {
    ExprPtr left = parseComparison();
    while (match(TokenType::EQ) || match(TokenType::NE)) {
        Token op = tokens[pos - 1];
        ExprPtr right = parseComparison();
        left = std::make_shared<BinaryOpExpr>(op.text, left, right);
    }
    return left;
}

ExprPtr Parser::parseComparison() {
    ExprPtr left = parseBitOr();
    while (true) {
        if (match({TokenType::LT, TokenType::GT, TokenType::LE, TokenType::GE, TokenType::IN})) {
            Token op = tokens[pos - 1];
            ExprPtr right = parseBitOr();
            left = std::make_shared<BinaryOpExpr>(op.text, left, right);
            continue;
        }
        if (match(TokenType::IS)) {
            std::string opText = "is";
            if (match(TokenType::NOT)) {
                opText = "is not";
            }
            ExprPtr right = parseBitOr();
            left = std::make_shared<BinaryOpExpr>(opText, left, right);
            continue;
        }
        if (check(TokenType::NOT) && peek(1).type == TokenType::IN) {
            advance();
            advance();
            ExprPtr right = parseBitOr();
            left = std::make_shared<BinaryOpExpr>("not in", left, right);
            continue;
        }
        break;
    }
    return left;
}

ExprPtr Parser::parseBitOr() {
    ExprPtr left = parseTerm();
    while (match(TokenType::PIPE)) {
        Token op = tokens[pos - 1];
        ExprPtr right = parseTerm();
        left = std::make_shared<BinaryOpExpr>(op.text, left, right);
    }
    return left;
}

ExprPtr Parser::parseTerm() {
    ExprPtr left = parseFactor();
    while (match({TokenType::PLUS, TokenType::MINUS})) {
        Token op = tokens[pos - 1];
        ExprPtr right = parseFactor();
        left = std::make_shared<BinaryOpExpr>(op.text, left, right);
    }
    return left;
}

ExprPtr Parser::parseFactor() {
    ExprPtr left = parseUnary();
    while (match({TokenType::STAR, TokenType::SLASH, TokenType::PERCENT, TokenType::FLOOR_DIV})) {
        Token op = tokens[pos - 1];
        ExprPtr right = parseUnary();
        left = std::make_shared<BinaryOpExpr>(op.text, left, right);
    }
    return left;
}

ExprPtr Parser::parseUnary() {
    if (match({TokenType::MINUS, TokenType::NOT, TokenType::AWAIT})) {
        Token op = tokens[pos - 1];
        ExprPtr operand = parseUnary();
        return std::make_shared<UnaryOpExpr>(op.text, operand);
    }
    return parsePower();
}

ExprPtr Parser::parsePower() {
    ExprPtr left = parseCall();
    if (match(TokenType::POWER)) {
        Token op = tokens[pos - 1];
        ExprPtr right = parsePower();
        left = std::make_shared<BinaryOpExpr>(op.text, left, right);
    }
    return left;
}

ExprPtr Parser::parseCall() {
    ExprPtr expr = parsePrimary();

    while (true) {
        if (match(TokenType::LPAREN)) {
            std::vector<ExprPtr> args;
            std::vector<std::pair<std::string, ExprPtr>> keywordArgs;
            bool seenKeywordArg = false;
            if (!check(TokenType::RPAREN)) {
                if (check(TokenType::IDENTIFIER) && peek(1).type == TokenType::ASSIGN) {
                    Token kwTok = advance();
                    advance(); // consume '='
                    keywordArgs.emplace_back(kwTok.text, parseExpression());
                    seenKeywordArg = true;
                } else {
                    args.push_back(parseExpression());
                }
                while (match(TokenType::COMMA)) {
                    if (check(TokenType::IDENTIFIER) && peek(1).type == TokenType::ASSIGN) {
                        Token kwTok = advance();
                        advance(); // consume '='
                        keywordArgs.emplace_back(kwTok.text, parseExpression());
                        seenKeywordArg = true;
                    } else {
                        if (seenKeywordArg) {
                            throw ParseError(
                                "Positional arguments cannot appear after keyword arguments");
                        }
                        args.push_back(parseExpression());
                    }
                }
            }
            expect(TokenType::RPAREN, "Expected ')' after arguments");
            if (auto var = std::dynamic_pointer_cast<VariableExpr>(expr)) {
                if (!keywordArgs.empty() && (var->name == "range" || var->name == "enumerate")) {
                    throw ParseError(var->name + "() does not support keyword arguments");
                }
                if (var->name == "range") {
                    ExprPtr start, end, step;
                    if (args.size() == 1) {
                        start = std::make_shared<IntLiteral>(0);
                        end = args[0];
                    } else if (args.size() == 2) {
                        start = args[0];
                        end = args[1];
                    } else if (args.size() == 3) {
                        start = args[0];
                        end = args[1];
                        step = args[2];
                    } else {
                        throw ParseError("range() takes 1, 2, or 3 arguments, got " +
                                         std::to_string(args.size()));
                    }
                    expr = std::make_shared<RangeExpr>(start, end, step);
                } else if (var->name == "enumerate") {
                    if (args.size() != 1) {
                        throw ParseError("enumerate() takes exactly 1 argument, got " +
                                         std::to_string(args.size()));
                    }
                    expr = std::make_shared<EnumerateExpr>(args[0]);
                } else {
                    expr = std::make_shared<CallExpr>(var->name, args, keywordArgs);
                }
            } else {
                throw ParseError("Expected function name before '('");
            }
        } else if (match(TokenType::LBRACKET)) {
            ExprPtr start = nullptr;
            ExprPtr stop = nullptr;
            ExprPtr step = nullptr;

            if (!check(TokenType::COLON)) {
                start = parseExpression();
            }

            if (match(TokenType::COLON)) {
                if (!check(TokenType::COLON) && !check(TokenType::RBRACKET)) {
                    stop = parseExpression();
                }
                if (match(TokenType::COLON)) {
                    if (!check(TokenType::RBRACKET)) {
                        step = parseExpression();
                    }
                }
                expect(TokenType::RBRACKET, "Expected ']' after slice");
                expr = std::make_shared<SliceExpr>(expr, start, stop, step);
            } else {
                expect(TokenType::RBRACKET, "Expected ']' after index");
                expr = std::make_shared<IndexExpr>(expr, start);
            }
        } else if (match(TokenType::DOT)) {
            Token memberTok = expect(TokenType::IDENTIFIER, "Expected member name after '.'");
            if (check(TokenType::LPAREN)) {
                expect(TokenType::LPAREN, "Expected '(' after method name");
                std::vector<ExprPtr> args;
                if (!check(TokenType::RPAREN)) {
                    args.push_back(parseExpression());
                    while (match(TokenType::COMMA)) {
                        args.push_back(parseExpression());
                    }
                }
                expect(TokenType::RPAREN, "Expected ')' after method arguments");
                expr = std::make_shared<MethodCallExpr>(expr, memberTok.text, args);
            } else {
                expr = std::make_shared<MemberAccessExpr>(expr, memberTok.text);
            }
        } else {
            break;
        }
    }
    return expr;
}

ExprPtr Parser::parsePrimary() {
    if (match(TokenType::TRUE))
        return std::make_shared<BoolLiteral>(true);
    if (match(TokenType::FALSE))
        return std::make_shared<BoolLiteral>(false);
    if (match(TokenType::NONE_LITERAL)) {
        auto lit = std::make_shared<IntLiteral>(0);
        lit->exprType = Type::NONE;
        return lit;
    }
    if (match(TokenType::INT_LITERAL)) {
        return std::make_shared<IntLiteral>(std::stoi(tokens[pos - 1].text));
    }
    if (match(TokenType::FLOAT_LITERAL)) {
        return std::make_shared<FloatLiteral>(std::stof(tokens[pos - 1].text));
    }
    if (match(TokenType::STRING_LITERAL)) {
        return std::make_shared<StringLiteral>(tokens[pos - 1].text);
    }
    if (match(TokenType::IDENTIFIER)) {
        return std::make_shared<VariableExpr>(tokens[pos - 1].text);
    }
    if (match(TokenType::TYPE_LIST) || match(TokenType::TYPE_TUPLE) || match(TokenType::TYPE_SET) ||
        match(TokenType::TYPE_DICT)) {
        return std::make_shared<VariableExpr>(tokens[pos - 1].text);
    }
    if (match(TokenType::LPAREN)) {
        bool mightBeTuple = false;
        ExprPtr firstExpr = nullptr;

        if (!check(TokenType::RPAREN)) {
            firstExpr = parseExpression();
            mightBeTuple = check(TokenType::COMMA);
        }

        if (mightBeTuple) {
            std::vector<ExprPtr> elements;
            std::vector<Type> elemTypes;
            elements.push_back(firstExpr);
            elemTypes.push_back(firstExpr->exprType);

            while (match(TokenType::COMMA)) {
                if (check(TokenType::RPAREN))
                    break;
                ExprPtr elem = parseExpression();
                elements.push_back(elem);
                elemTypes.push_back(elem->exprType);
            }

            expect(TokenType::RPAREN, "Expected ')' after tuple elements");
            return std::make_shared<TupleLiteral>(elements, elemTypes);
        } else {
            if (firstExpr) {
                expect(TokenType::RPAREN, "Expected ')' after expression");
                return firstExpr;
            } else {
                expect(TokenType::RPAREN, "Expected ')' or expression");
                return std::make_shared<TupleLiteral>(std::vector<ExprPtr>{}, std::vector<Type>{});
            }
        }
    }
    if (match(TokenType::LBRACKET)) {
        std::vector<ExprPtr> elements;
        Type elemType = Type::UNKNOWN;

        if (!check(TokenType::RBRACKET)) {
            ExprPtr firstElem = parseExpression();

            if (match(TokenType::FOR)) {
                Token varTok = expect(TokenType::IDENTIFIER, "Expected variable name after 'for'");
                expect(TokenType::IN, "Expected 'in' after variable name");
                ExprPtr iterable = parseExpression();
                expect(TokenType::RBRACKET, "Expected ']' after comprehension iterable");
                return std::make_shared<ListComprehensionExpr>(varTok.text, iterable, firstElem);
            }

            elements.push_back(firstElem);
            elemType = firstElem->exprType;

            while (match(TokenType::COMMA)) {
                ExprPtr elem = parseExpression();
                elements.push_back(elem);
            }
        }
        expect(TokenType::RBRACKET, "Expected ']' after list elements");
        return std::make_shared<ListLiteral>(elements, elemType);
    }
    if (match(TokenType::LBRACE)) {
        if (check(TokenType::RBRACE)) {
            expect(TokenType::RBRACE, "Expected '}' after set/dict elements");
            return std::make_shared<SetLiteral>(std::vector<ExprPtr>{}, Type::UNKNOWN);
        }

        ExprPtr firstItem = parseExpression();

        if (check(TokenType::COLON)) {
            advance();
            ExprPtr firstValue = parseExpression();

            if (match(TokenType::FOR)) {
                Token varTok = expect(TokenType::IDENTIFIER, "Expected variable name after 'for'");
                expect(TokenType::IN, "Expected 'in' after variable name");
                ExprPtr iterable = parseExpression();
                expect(TokenType::RBRACE, "Expected '}' after dict comprehension iterable");
                return std::make_shared<DictComprehensionExpr>(varTok.text, iterable, firstItem,
                                                               firstValue);
            }

            std::vector<ExprPtr> keys;
            std::vector<ExprPtr> values;
            Type keyType = firstItem->exprType;
            Type valueType = firstValue->exprType;
            keys.push_back(firstItem);
            values.push_back(firstValue);

            while (match(TokenType::COMMA)) {
                if (check(TokenType::RBRACE))
                    break;
                ExprPtr key = parseExpression();
                expect(TokenType::COLON, "Expected ':' after dict key");
                ExprPtr value = parseExpression();
                keys.push_back(key);
                values.push_back(value);
            }
            expect(TokenType::RBRACE, "Expected '}' after dict elements");
            return std::make_shared<DictLiteral>(keys, values, keyType, valueType);
        } else {
            std::vector<ExprPtr> elements;
            Type elemType = firstItem->exprType;
            elements.push_back(firstItem);

            while (match(TokenType::COMMA)) {
                if (check(TokenType::RBRACE))
                    break;
                ExprPtr elem = parseExpression();
                elements.push_back(elem);
            }
            expect(TokenType::RBRACE, "Expected '}' after set elements");
            return std::make_shared<SetLiteral>(elements, elemType);
        }
    }

    throw ParseError("Unexpected token in expression: " + tokenTypeToString(current().type) +
                     " at line " + std::to_string(current().line));
}
