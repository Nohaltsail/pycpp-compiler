#include "lexer.h"

#include <cctype>
#include <iostream>

Lexer::Lexer(std::string source) : source(std::move(source)), pos(0), line(1), column(1) {
    indentStack.push_back(0);
}

char Lexer::peek(size_t offset) const {
    size_t idx = pos + offset;
    if (idx >= source.size())
        return '\0';
    return source[idx];
}

char Lexer::advance() {
    if (pos >= source.size())
        return '\0';
    char c = source[pos++];
    if (c == '\n') {
        line++;
        column = 1;
    } else {
        column++;
    }
    return c;
}

bool Lexer::match(char expected) {
    if (peek() == expected) {
        advance();
        return true;
    }
    return false;
}

Token Lexer::makeToken(TokenType type, const std::string& text) {
    return Token{type, text, line, column - static_cast<int>(text.length())};
}

void Lexer::skipWhitespace() {
    while (true) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\r') {
            advance();
        } else {
            break;
        }
    }
}

void Lexer::skipComment() {
    if (peek() == '#') {
        while (peek() != '\n' && peek() != '\0') {
            advance();
        }
    }
}

Token Lexer::readString() {
    advance(); // 消耗起始引号
    std::string value;
    while (peek() != '"' && peek() != '\0') {
        if (peek() == '\\') {
            advance();
            char c = advance();
            switch (c) {
                case 'n':
                    value += '\n';
                    break;
                case 't':
                    value += '\t';
                    break;
                case '\\':
                    value += '\\';
                    break;
                case '"':
                    value += '"';
                    break;
                default:
                    value += c;
                    break;
            }
        } else {
            value += advance();
        }
    }
    if (peek() != '"') {
        throw LexerError("Unterminated string literal at line " + std::to_string(line));
    }
    advance(); // 消耗结束引号
    return makeToken(TokenType::STRING_LITERAL, value);
}

Token Lexer::readNumber() {
    std::string value;
    while (std::isdigit(peek())) {
        value += advance();
    }
    if (peek() == '.' && std::isdigit(peek(1))) {
        value += advance(); // 消耗小数点
        while (std::isdigit(peek())) {
            value += advance();
        }
        return makeToken(TokenType::FLOAT_LITERAL, value);
    }
    return makeToken(TokenType::INT_LITERAL, value);
}

Token Lexer::readIdentifier() {
    std::string value;
    while (std::isalnum(peek()) || peek() == '_') {
        value += advance();
    }

    // 检查关键字
    if (value == "def")
        return makeToken(TokenType::DEF, value);
    if (value == "if")
        return makeToken(TokenType::IF, value);
    if (value == "else")
        return makeToken(TokenType::ELSE, value);
    if (value == "elif")
        return makeToken(TokenType::ELIF, value);
    if (value == "while")
        return makeToken(TokenType::WHILE, value);
    if (value == "return")
        return makeToken(TokenType::RETURN, value);
    if (value == "yield")
        return makeToken(TokenType::YIELD, value);
    if (value == "async")
        return makeToken(TokenType::ASYNC, value);
    if (value == "await")
        return makeToken(TokenType::AWAIT, value);
    if (value == "print")
        return makeToken(TokenType::PRINT, value);
    if (value == "import")
        return makeToken(TokenType::IMPORT, value);
    if (value == "from")
        return makeToken(TokenType::FROM, value);
    if (value == "as")
        return makeToken(TokenType::AS, value);
    if (value == "for")
        return makeToken(TokenType::FOR, value);
    if (value == "in")
        return makeToken(TokenType::IN, value);
    if (value == "class")
        return makeToken(TokenType::CLASS, value);
    if (value == "try")
        return makeToken(TokenType::TRY, value);
    if (value == "except")
        return makeToken(TokenType::EXCEPT, value);
    if (value == "finally")
        return makeToken(TokenType::FINALLY, value);
    if (value == "raise")
        return makeToken(TokenType::RAISE, value);
    if (value == "with")
        return makeToken(TokenType::WITH, value);
    if (value == "global")
        return makeToken(TokenType::GLOBAL, value);
    if (value == "nonlocal")
        return makeToken(TokenType::NONLOCAL, value);
    if (value == "local")
        return makeToken(TokenType::LOCAL, value);
    if (value == "assert")
        return makeToken(TokenType::ASSERT, value);
    if (value == "del")
        return makeToken(TokenType::DEL, value);
    if (value == "is")
        return makeToken(TokenType::IS, value);
    if (value == "static")
        return makeToken(TokenType::STATIC, value);
    if (value == "pass")
        return makeToken(TokenType::PASS, value);
    if (value == "break")
        return makeToken(TokenType::BREAK, value);
    if (value == "continue")
        return makeToken(TokenType::CONTINUE, value);
    if (value == "and")
        return makeToken(TokenType::AND, value);
    if (value == "or")
        return makeToken(TokenType::OR, value);
    if (value == "not")
        return makeToken(TokenType::NOT, value);
    if (value == "lambda")
        return makeToken(TokenType::LAMBDA, value);
    if (value == "True")
        return makeToken(TokenType::TRUE, value);
    if (value == "False")
        return makeToken(TokenType::FALSE, value);
    if (value == "None")
        return makeToken(TokenType::NONE_LITERAL, value);
    if (value == "int")
        return makeToken(TokenType::TYPE_INT, value);
    if (value == "float")
        return makeToken(TokenType::TYPE_FLOAT, value);
    if (value == "bool")
        return makeToken(TokenType::TYPE_BOOL, value);
    if (value == "str")
        return makeToken(TokenType::TYPE_STRING, value);
    if (value == "void")
        return makeToken(TokenType::TYPE_VOID, value);
    if (value == "list")
        return makeToken(TokenType::TYPE_LIST, value);
    if (value == "tuple")
        return makeToken(TokenType::TYPE_TUPLE, value);
    if (value == "set")
        return makeToken(TokenType::TYPE_SET, value);
    if (value == "dict")
        return makeToken(TokenType::TYPE_DICT, value);
    if (value == "Optional")
        return makeToken(TokenType::TYPE_OPTIONAL, value);

    return makeToken(TokenType::IDENTIFIER, value);
}

void Lexer::processIndentation(std::vector<Token>& tokens) {
    // 处理行首缩进
    std::vector<Token> result;
    bool atLineStart = true;
    int currentIndent = 0;

    for (size_t i = 0; i < tokens.size(); ++i) {
        Token& tok = tokens[i];

        if (tok.type == TokenType::NEWLINE) {
            result.push_back(tok);
            atLineStart = true;
            currentIndent = 0;
            continue;
        }

        if (atLineStart &&
            (tok.type == TokenType::INT_LITERAL || tok.type == TokenType::FLOAT_LITERAL ||
             tok.type == TokenType::STRING_LITERAL || tok.type == TokenType::IDENTIFIER ||
             tok.type == TokenType::BOOL_LITERAL)) {
            // 正常情况下不会发生，但做防御性处理
            atLineStart = false;
            result.push_back(tok);
            continue;
        }

        if (atLineStart) {
            atLineStart = false;
        }

        result.push_back(tok);
    }

    tokens = std::move(result);
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;

    while (peek() != '\0') {
        skipWhitespace();

        if (peek() == '#') {
            skipComment();
            continue;
        }

        // 处理换行和缩进
        if (peek() == '\n') {
            advance();
            tokens.push_back(makeToken(TokenType::NEWLINE, "\\n"));

            // 计算下一行的缩进
            int indent = 0;
            while (peek() == ' ') {
                indent++;
                advance();
            }
            if (peek() == '#') {
                skipComment();
                continue;
            }
            if (peek() == '\n' || peek() == '\0') {
                continue; // 空行
            }

            if (indent > indentStack.back()) {
                indentStack.push_back(indent);
                tokens.push_back(makeToken(TokenType::INDENT, "INDENT"));
            } else if (indent < indentStack.back()) {
                while (indent < indentStack.back()) {
                    indentStack.pop_back();
                    tokens.push_back(makeToken(TokenType::DEDENT, "DEDENT"));
                }
                if (indent != indentStack.back()) {
                    throw LexerError("Inconsistent indentation at line " + std::to_string(line));
                }
            }
            continue;
        }

        char c = peek();

        // 跳过非行首的空白字符
        if (c == ' ' || c == '\t' || c == '\r') {
            advance();
            continue;
        }

        if (c == '\0')
            break;

        if (c == '"') {
            tokens.push_back(readString());
            continue;
        }

        if (std::isdigit(c)) {
            tokens.push_back(readNumber());
            continue;
        }

        if (std::isalpha(c) || c == '_') {
            tokens.push_back(readIdentifier());
            continue;
        }

        // 双字符运算符
        if (c == '-' && peek(1) == '>') {
            advance();
            advance();
            tokens.push_back(makeToken(TokenType::ARROW, "->"));
            continue;
        }
        if (c == '=' && peek(1) == '=') {
            advance();
            advance();
            tokens.push_back(makeToken(TokenType::EQ, "=="));
            continue;
        }
        if (c == '*' && peek(1) == '*' && peek(2) == '=') {
            advance();
            advance();
            advance();
            tokens.push_back(makeToken(TokenType::POWER_ASSIGN, "**="));
            continue;
        }
        if (c == '/' && peek(1) == '/' && peek(2) == '=') {
            advance();
            advance();
            advance();
            tokens.push_back(makeToken(TokenType::FLOOR_DIV_ASSIGN, "//="));
            continue;
        }
        if (c == '+' && peek(1) == '=') {
            advance();
            advance();
            tokens.push_back(makeToken(TokenType::PLUS_ASSIGN, "+="));
            continue;
        }
        if (c == '-' && peek(1) == '=') {
            advance();
            advance();
            tokens.push_back(makeToken(TokenType::MINUS_ASSIGN, "-="));
            continue;
        }
        if (c == '*' && peek(1) == '=') {
            advance();
            advance();
            tokens.push_back(makeToken(TokenType::STAR_ASSIGN, "*="));
            continue;
        }
        if (c == '/' && peek(1) == '=') {
            advance();
            advance();
            tokens.push_back(makeToken(TokenType::SLASH_ASSIGN, "/="));
            continue;
        }
        if (c == '%' && peek(1) == '=') {
            advance();
            advance();
            tokens.push_back(makeToken(TokenType::PERCENT_ASSIGN, "%="));
            continue;
        }
        if (c == '|' && peek(1) == '=') {
            advance();
            advance();
            tokens.push_back(makeToken(TokenType::PIPE_ASSIGN, "|="));
            continue;
        }
        if (c == '*' && peek(1) == '*') {
            advance();
            advance();
            tokens.push_back(makeToken(TokenType::POWER, "**"));
            continue;
        }
        if (c == '/' && peek(1) == '/') {
            advance();
            advance();
            tokens.push_back(makeToken(TokenType::FLOOR_DIV, "//"));
            continue;
        }
        if (c == '!' && peek(1) == '=') {
            advance();
            advance();
            tokens.push_back(makeToken(TokenType::NE, "!="));
            continue;
        }
        if (c == '<' && peek(1) == '=') {
            advance();
            advance();
            tokens.push_back(makeToken(TokenType::LE, "<="));
            continue;
        }
        if (c == '>' && peek(1) == '=') {
            advance();
            advance();
            tokens.push_back(makeToken(TokenType::GE, ">="));
            continue;
        }

        // 单字符运算符
        switch (c) {
            case '+':
                advance();
                tokens.push_back(makeToken(TokenType::PLUS, "+"));
                break;
            case '-':
                advance();
                tokens.push_back(makeToken(TokenType::MINUS, "-"));
                break;
            case '*':
                advance();
                tokens.push_back(makeToken(TokenType::STAR, "*"));
                break;
            case '/':
                advance();
                tokens.push_back(makeToken(TokenType::SLASH, "/"));
                break;
            case '%':
                advance();
                tokens.push_back(makeToken(TokenType::PERCENT, "%"));
                break;
            case '|':
                advance();
                tokens.push_back(makeToken(TokenType::PIPE, "|"));
                break;
            case '=':
                advance();
                tokens.push_back(makeToken(TokenType::ASSIGN, "="));
                break;
            case '<':
                advance();
                tokens.push_back(makeToken(TokenType::LT, "<"));
                break;
            case '>':
                advance();
                tokens.push_back(makeToken(TokenType::GT, ">"));
                break;
            case '.':
                advance();
                tokens.push_back(makeToken(TokenType::DOT, "."));
                break;
            case ':':
                advance();
                tokens.push_back(makeToken(TokenType::COLON, ":"));
                break;
            case ',':
                advance();
                tokens.push_back(makeToken(TokenType::COMMA, ","));
                break;
            case '(':
                advance();
                tokens.push_back(makeToken(TokenType::LPAREN, "("));
                break;
            case ')':
                advance();
                tokens.push_back(makeToken(TokenType::RPAREN, ")"));
                break;
            case '@':
                advance();
                tokens.push_back(makeToken(TokenType::AT, "@"));
                break;
            case '[':
                advance();
                tokens.push_back(makeToken(TokenType::LBRACKET, "["));
                break;
            case ']':
                advance();
                tokens.push_back(makeToken(TokenType::RBRACKET, "]"));
                break;
            case '{':
                advance();
                tokens.push_back(makeToken(TokenType::LBRACE, "{"));
                break;
            case '}':
                advance();
                tokens.push_back(makeToken(TokenType::RBRACE, "}"));
                break;
            default:
                throw LexerError(std::string("Unexpected character: ") + c + " at line " +
                                 std::to_string(line));
        }
    }

    // 添加最终的 DEDENT
    while (indentStack.size() > 1) {
        indentStack.pop_back();
        tokens.push_back(makeToken(TokenType::DEDENT, "DEDENT"));
    }

    tokens.push_back(makeToken(TokenType::END, "END"));
    return tokens;
}

std::string tokenTypeToString(TokenType type) {
    switch (type) {
        case TokenType::INT_LITERAL:
            return "INT_LITERAL";
        case TokenType::FLOAT_LITERAL:
            return "FLOAT_LITERAL";
        case TokenType::STRING_LITERAL:
            return "STRING_LITERAL";
        case TokenType::BOOL_LITERAL:
            return "BOOL_LITERAL";
        case TokenType::IDENTIFIER:
            return "IDENTIFIER";
        case TokenType::DEF:
            return "DEF";
        case TokenType::IF:
            return "IF";
        case TokenType::ELSE:
            return "ELSE";
        case TokenType::ELIF:
            return "ELIF";
        case TokenType::WHILE:
            return "WHILE";
        case TokenType::RETURN:
            return "RETURN";
        case TokenType::YIELD:
            return "YIELD";
        case TokenType::ASYNC:
            return "ASYNC";
        case TokenType::AWAIT:
            return "AWAIT";
        case TokenType::PRINT:
            return "PRINT";
        case TokenType::IMPORT:
            return "IMPORT";
        case TokenType::FROM:
            return "FROM";
        case TokenType::AS:
            return "AS";
        case TokenType::FOR:
            return "FOR";
        case TokenType::IN:
            return "IN";
        case TokenType::CLASS:
            return "CLASS";
        case TokenType::TRY:
            return "TRY";
        case TokenType::EXCEPT:
            return "EXCEPT";
        case TokenType::FINALLY:
            return "FINALLY";
        case TokenType::RAISE:
            return "RAISE";
        case TokenType::WITH:
            return "WITH";
        case TokenType::GLOBAL:
            return "GLOBAL";
        case TokenType::NONLOCAL:
            return "NONLOCAL";
        case TokenType::LOCAL:
            return "LOCAL";
        case TokenType::ASSERT:
            return "ASSERT";
        case TokenType::DEL:
            return "DEL";
        case TokenType::IS:
            return "IS";
        case TokenType::PASS:
            return "PASS";
        case TokenType::BREAK:
            return "BREAK";
        case TokenType::CONTINUE:
            return "CONTINUE";
        case TokenType::AND:
            return "AND";
        case TokenType::LAMBDA:
            return "LAMBDA";
        case TokenType::OR:
            return "OR";
        case TokenType::NOT:
            return "NOT";
        case TokenType::TRUE:
            return "TRUE";
        case TokenType::FALSE:
            return "FALSE";
        case TokenType::TYPE_INT:
            return "TYPE_INT";
        case TokenType::TYPE_FLOAT:
            return "TYPE_FLOAT";
        case TokenType::TYPE_BOOL:
            return "TYPE_BOOL";
        case TokenType::TYPE_STRING:
            return "TYPE_STRING";
        case TokenType::TYPE_VOID:
            return "TYPE_VOID";
        case TokenType::TYPE_LIST:
            return "TYPE_LIST";
        case TokenType::TYPE_TUPLE:
            return "TYPE_TUPLE";
        case TokenType::TYPE_SET:
            return "TYPE_SET";
        case TokenType::TYPE_DICT:
            return "TYPE_DICT";
        case TokenType::TYPE_OPTIONAL:
            return "TYPE_OPTIONAL";
        case TokenType::NONE_LITERAL:
            return "NONE_LITERAL";
        case TokenType::PLUS:
            return "PLUS";
        case TokenType::MINUS:
            return "MINUS";
        case TokenType::STAR:
            return "STAR";
        case TokenType::SLASH:
            return "SLASH";
        case TokenType::PERCENT:
            return "PERCENT";
        case TokenType::PIPE:
            return "PIPE";
        case TokenType::PLUS_ASSIGN:
            return "PLUS_ASSIGN";
        case TokenType::MINUS_ASSIGN:
            return "MINUS_ASSIGN";
        case TokenType::STAR_ASSIGN:
            return "STAR_ASSIGN";
        case TokenType::SLASH_ASSIGN:
            return "SLASH_ASSIGN";
        case TokenType::PERCENT_ASSIGN:
            return "PERCENT_ASSIGN";
        case TokenType::PIPE_ASSIGN:
            return "PIPE_ASSIGN";
        case TokenType::FLOOR_DIV:
            return "FLOOR_DIV";
        case TokenType::FLOOR_DIV_ASSIGN:
            return "FLOOR_DIV_ASSIGN";
        case TokenType::POWER:
            return "POWER";
        case TokenType::POWER_ASSIGN:
            return "POWER_ASSIGN";
        case TokenType::ASSIGN:
            return "ASSIGN";
        case TokenType::EQ:
            return "EQ";
        case TokenType::NE:
            return "NE";
        case TokenType::LT:
            return "LT";
        case TokenType::GT:
            return "GT";
        case TokenType::LE:
            return "LE";
        case TokenType::GE:
            return "GE";
        case TokenType::ARROW:
            return "ARROW";
        case TokenType::COLON:
            return "COLON";
        case TokenType::COMMA:
            return "COMMA";
        case TokenType::DOT:
            return "DOT";
        case TokenType::AT:
            return "AT";
        case TokenType::LPAREN:
            return "LPAREN";
        case TokenType::RPAREN:
            return "RPAREN";
        case TokenType::LBRACKET:
            return "LBRACKET";
        case TokenType::RBRACKET:
            return "RBRACKET";
        case TokenType::LBRACE:
            return "LBRACE";
        case TokenType::RBRACE:
            return "RBRACE";
        case TokenType::NEWLINE:
            return "NEWLINE";
        case TokenType::INDENT:
            return "INDENT";
        case TokenType::DEDENT:
            return "DEDENT";
        case TokenType::END:
            return "END";
        default:
            return "UNKNOWN";
    }
}
