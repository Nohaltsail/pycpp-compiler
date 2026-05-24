#ifndef LEXER_H
#define LEXER_H

#include <stdexcept>
#include <string>
#include <vector>

enum class TokenType {
    // 字面量
    INT_LITERAL,
    FLOAT_LITERAL,
    STRING_LITERAL,
    BOOL_LITERAL,
    NONE_LITERAL,
    // 标识符
    IDENTIFIER,
    // 关键字
    DEF,
    IF,
    ELSE,
    ELIF,
    WHILE,
    RETURN,
    YIELD,
    ASYNC,
    AWAIT,
    PRINT,
    AND,
    OR,
    NOT,
    TRUE,
    FALSE,
    LAMBDA,
    IMPORT,
    FROM,
    AS,
    FOR,
    IN,
    CLASS,
    TRY,
    EXCEPT,
    FINALLY,
    RAISE,
    WITH,
    GLOBAL,
    NONLOCAL,
    LOCAL,
    ASSERT,
    DEL,
    IS,
    STATIC,
    PASS,
    BREAK,
    CONTINUE,
    // 类型
    TYPE_INT,
    TYPE_FLOAT,
    TYPE_BOOL,
    TYPE_STRING,
    TYPE_VOID,
    TYPE_LIST,
    TYPE_TUPLE,
    TYPE_SET,
    TYPE_DICT,
    TYPE_OPTIONAL,
    // 运算符
    PLUS,
    MINUS,
    STAR,
    SLASH,
    PERCENT,
    PIPE,
    PLUS_ASSIGN,
    MINUS_ASSIGN,
    STAR_ASSIGN,
    SLASH_ASSIGN,
    PERCENT_ASSIGN,
    PIPE_ASSIGN,
    FLOOR_DIV,
    FLOOR_DIV_ASSIGN,
    POWER,
    POWER_ASSIGN,
    ASSIGN,
    EQ,
    NE,
    LT,
    GT,
    LE,
    GE,
    ARROW, // ->
    COLON, // :
    COMMA,
    DOT,
    AT,
    LPAREN,
    RPAREN,
    LBRACKET,
    RBRACKET, // [, ]
    LBRACE,
    RBRACE, // {, }
    NEWLINE,
    INDENT,
    DEDENT,
    END,
    UNKNOWN
};

struct Token {
    TokenType type;
    std::string text;
    int line;
    int column;
};

class LexerError : public std::runtime_error {
  public:
    explicit LexerError(const std::string& msg) : std::runtime_error(msg) {}
};

class Lexer {
  public:
    explicit Lexer(std::string source);
    std::vector<Token> tokenize();

  private:
    std::string source;
    size_t pos;
    int line;
    int column;
    std::vector<int> indentStack;

    char peek(size_t offset = 0) const;
    char advance();
    bool match(char expected);
    void skipWhitespace();
    void skipComment();
    Token makeToken(TokenType type, const std::string& text);
    Token readString();
    Token readNumber();
    Token readIdentifier();
    void processIndentation(std::vector<Token>& tokens);
};

std::string tokenTypeToString(TokenType type);

#endif
