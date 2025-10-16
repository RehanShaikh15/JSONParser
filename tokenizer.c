#include "tokenizer.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

/* safe substring duplicate */
static char *substr_dup(const char *s, size_t a, size_t b) {
    size_t n = (b > a) ? (b - a) : 0;
    char *r = malloc(n + 1);
    if (n) memcpy(r, s + a, n);
    r[n] = '\0';
    return r;
}

void tokenizer_init(Tokenizer *tk, const char *input) {
    tk->src = input ? input : "";
    tk->pos = 0;
    tk->len = strlen(tk->src);
}

static char peek(Tokenizer *tk) {
    return (tk->pos < tk->len) ? tk->src[tk->pos] : '\0';
}
static char advance(Tokenizer *tk) {
    char c = peek(tk);
    if (tk->pos < tk->len) tk->pos++;
    return c;
}
static void skip_ws(Tokenizer *tk) {
    while (isspace((unsigned char)peek(tk))) advance(tk);
}

Token tokenizer_next(Tokenizer *tk) {
    skip_ws(tk);
    Token tok = {T_EOF, NULL, tk->pos};
    char c = peek(tk);
    if (c == '\0') { tok.type = T_EOF; return tok; }

    if (c == '{') { advance(tk); tok.type = T_LBRACE; return tok; }
    if (c == '}') { advance(tk); tok.type = T_RBRACE; return tok; }
    if (c == '[') { advance(tk); tok.type = T_LBRACKET; return tok; }
    if (c == ']') { advance(tk); tok.type = T_RBRACKET; return tok; }
    if (c == ':') { advance(tk); tok.type = T_COLON; return tok; }
    if (c == ',') { advance(tk); tok.type = T_COMMA; return tok; }

    if (c == '"') {
        // parse string with basic escape handling
        size_t start = tk->pos + 1;
        advance(tk); // skip opening "
        int err = 0;
        while (1) {
            char p = peek(tk);
            if (p == '\0') { err = 1; break; }
            if (p == '"') break;
            if (p == '\\') {
                // skip backslash and next char safely
                advance(tk);
                if (peek(tk) == '\0') { err = 1; break; }
                advance(tk);
            } else {
                advance(tk);
            }
        }
        if (err) {
            tok.type = T_ERROR;
            tok.lexeme = strdup("Unterminated string");
            return tok;
        }
        size_t end = tk->pos; // position of closing "
        char *raw = substr_dup(tk->src, start, end);
        advance(tk); // skip closing "
        // unescape simple sequences into lexeme
        size_t rlen = strlen(raw);
        char *out = malloc(rlen + 1);
        size_t wi = 0;
        for (size_t i = 0; i < rlen; ++i) {
            if (raw[i] == '\\' && i + 1 < rlen) {
                char esc = raw[i+1];
                switch (esc) {
                    case '"': out[wi++] = '"'; break;
                    case '\\': out[wi++] = '\\'; break;
                    case '/': out[wi++] = '/'; break;
                    case 'b': out[wi++] = '\b'; break;
                    case 'f': out[wi++] = '\f'; break;
                    case 'n': out[wi++] = '\n'; break;
                    case 'r': out[wi++] = '\r'; break;
                    case 't': out[wi++] = '\t'; break;
                    default: out[wi++] = esc; break;
                }
                i++;
            } else {
                out[wi++] = raw[i];
            }
        }
        out[wi] = '\0';
        free(raw);
        tok.type = T_STRING;
        tok.lexeme = out;
        tok.pos = start - 1;
        return tok;
    }

    if (c == '-' || isdigit((unsigned char)c)) {
        size_t start = tk->pos;
        if (c == '-') advance(tk);
        while (isdigit((unsigned char)peek(tk))) advance(tk);
        if (peek(tk) == '.') {
            advance(tk);
            while (isdigit((unsigned char)peek(tk))) advance(tk);
        }
        if (peek(tk) == 'e' || peek(tk) == 'E') {
            advance(tk);
            if (peek(tk) == '+' || peek(tk) == '-') advance(tk);
            while (isdigit((unsigned char)peek(tk))) advance(tk);
        }
        size_t end = tk->pos;
        tok.type = T_NUMBER;
        tok.lexeme = substr_dup(tk->src, start, end);
        tok.pos = start;
        return tok;
    }

    // literals
    if (strncmp(tk->src + tk->pos, "true", 4) == 0) {
        tk->pos += 4; tok.type = T_TRUE; return tok;
    }
    if (strncmp(tk->src + tk->pos, "false", 5) == 0) {
        tk->pos += 5; tok.type = T_FALSE; return tok;
    }
    if (strncmp(tk->src + tk->pos, "null", 4) == 0) {
        tk->pos += 4; tok.type = T_NULL; return tok;
    }

    // any other char is error
    {
        char buf[64];
        snprintf(buf, sizeof(buf), "Unexpected char '%c' at %zu", c, tk->pos);
        tok.type = T_ERROR;
        tok.lexeme = strdup(buf);
        advance(tk);
        return tok;
    }
}

Token tokenizer_peek(Tokenizer *tk) {
    size_t saved = tk->pos;
    Token t = tokenizer_next(tk);
    tk->pos = saved;
    return t;
}

void token_free(Token t) {
    if (t.lexeme) free(t.lexeme);
}
