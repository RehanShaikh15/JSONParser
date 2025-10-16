#ifndef TOKENIZER_H
#define TOKENIZER_H

#include <stddef.h>

typedef enum {
    T_LBRACE,    // {
    T_RBRACE,    // }
    T_LBRACKET,  // [
    T_RBRACKET,  // ]
    T_COLON,     // :
    T_COMMA,     // ,
    T_STRING,    // "..."
    T_NUMBER,    // 123, -3.14, 1e10
    T_TRUE,      // true
    T_FALSE,     // false
    T_NULL,      // null
    T_EOF,
    T_ERROR
} TokenType;

typedef struct {
    TokenType type;
    char *lexeme;      // owned heap string for STRING/NUMBER or error message, NULL otherwise
    size_t pos;        // start index in input (for diagnostics)
} Token;

typedef struct {
    const char *src;
    size_t pos;
    size_t len;
} Tokenizer;

void tokenizer_init(Tokenizer *tk, const char *input);
Token tokenizer_next(Tokenizer *tk);
Token tokenizer_peek(Tokenizer *tk);
void token_free(Token t);

#endif
