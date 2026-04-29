/*
 * lexer.c - Lexical Analyser for C
 * Core tokenizer implementation
 */

#include "lexer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Keywords in C (C99) */
static const char* keywords[] = {
    "auto", "break", "case", "char", "const", "continue", "default", "do",
    "double", "else", "enum", "extern", "float", "for", "goto", "if",
    "inline", "int", "long", "register", "restrict", "return", "short",
    "signed", "sizeof", "static", "struct", "switch", "typedef", "union",
    "unsigned", "void", "volatile", "while", "_Bool", "_Complex", "_Imaginary"
};
static const int num_keywords = sizeof(keywords) / sizeof(keywords[0]);

/* Lexer state */
typedef struct {
    const char* source;
    int pos;
    int line;
    int column;
    int length;
    
    Token* tokens;
    int token_count;
    int token_capacity;
    
    LexerError* errors;
    int error_count;
    int error_capacity;
} Lexer;

/* Forward declarations */
static void init_lexer(Lexer* lex, const char* source);
static void free_lexer(Lexer* lex);
static char peek(Lexer* lex);
static char peek_next(Lexer* lex);
static char advance(Lexer* lex);
static int is_at_end(Lexer* lex);
static void skip_whitespace(Lexer* lex);
static void add_token(Lexer* lex, TokenType type, const char* lexeme, int start_line, int start_col);
static void add_error(Lexer* lex, const char* message, int line, int column);
static int is_keyword(const char* str);
static void scan_token(Lexer* lex);
static void scan_identifier(Lexer* lex);
static void scan_number(Lexer* lex);
static void scan_string(Lexer* lex);
static void scan_char(Lexer* lex);
static void scan_single_line_comment(Lexer* lex);
static void scan_multi_line_comment(Lexer* lex);
static void scan_preprocessor(Lexer* lex);

/* Initialize the lexer */
static void init_lexer(Lexer* lex, const char* source) {
    lex->source = source;
    lex->pos = 0;
    lex->line = 1;
    lex->column = 1;
    lex->length = (int)strlen(source);
    
    lex->token_capacity = 256;
    lex->tokens = (Token*)malloc(sizeof(Token) * lex->token_capacity);
    lex->token_count = 0;
    
    lex->error_capacity = 16;
    lex->errors = (LexerError*)malloc(sizeof(LexerError) * lex->error_capacity);
    lex->error_count = 0;
}

/* Free lexer internal resources (not tokens, those are returned) */
static void free_lexer(Lexer* lex) {
    /* Tokens and errors are transferred to caller, don't free here */
}

/* Peek at current character */
static char peek(Lexer* lex) {
    if (is_at_end(lex)) return '\0';
    return lex->source[lex->pos];
}

/* Peek at next character */
static char peek_next(Lexer* lex) {
    if (lex->pos + 1 >= lex->length) return '\0';
    return lex->source[lex->pos + 1];
}

/* Advance to next character */
static char advance(Lexer* lex) {
    char c = lex->source[lex->pos];
    lex->pos++;
    if (c == '\n') {
        lex->line++;
        lex->column = 1;
    } else {
        lex->column++;
    }
    return c;
}

/* Check if at end of source */
static int is_at_end(Lexer* lex) {
    return lex->pos >= lex->length;
}

/* Skip whitespace characters */
static void skip_whitespace(Lexer* lex) {
    while (!is_at_end(lex)) {
        char c = peek(lex);
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance(lex);
        } else {
            break;
        }
    }
}

/* Add a token to the array */
static void add_token(Lexer* lex, TokenType type, const char* lexeme, int start_line, int start_col) {
    if (lex->token_count >= lex->token_capacity) {
        lex->token_capacity *= 2;
        lex->tokens = (Token*)realloc(lex->tokens, sizeof(Token) * lex->token_capacity);
    }
    
    Token* token = &lex->tokens[lex->token_count++];
    token->type = type;
    strncpy(token->lexeme, lexeme, 255);
    token->lexeme[255] = '\0';
    token->line = start_line;
    token->column = start_col;
}

/* Add an error */
static void add_error(Lexer* lex, const char* message, int line, int column) {
    if (lex->error_count >= lex->error_capacity) {
        lex->error_capacity *= 2;
        lex->errors = (LexerError*)realloc(lex->errors, sizeof(LexerError) * lex->error_capacity);
    }
    
    LexerError* error = &lex->errors[lex->error_count++];
    strncpy(error->message, message, 255);
    error->message[255] = '\0';
    error->line = line;
    error->column = column;
}

/* Check if string is a keyword */
static int is_keyword(const char* str) {
    for (int i = 0; i < num_keywords; i++) {
        if (strcmp(str, keywords[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

/* Scan an identifier or keyword */
static void scan_identifier(Lexer* lex) {
    int start_line = lex->line;
    int start_col = lex->column;
    int start_pos = lex->pos;
    
    while (!is_at_end(lex) && (isalnum(peek(lex)) || peek(lex) == '_')) {
        advance(lex);
    }
    
    int length = lex->pos - start_pos;
    if (length > 255) length = 255;
    
    char lexeme[256];
    strncpy(lexeme, lex->source + start_pos, length);
    lexeme[length] = '\0';
    
    TokenType type = is_keyword(lexeme) ? TOKEN_KEYWORD : TOKEN_IDENTIFIER;
    add_token(lex, type, lexeme, start_line, start_col);
}

/* Scan a number (integer or float) */
static void scan_number(Lexer* lex) {
    int start_line = lex->line;
    int start_col = lex->column;
    int start_pos = lex->pos;
    int is_float = 0;
    
    /* Check for hex or octal */
    if (peek(lex) == '0') {
        advance(lex);
        if (peek(lex) == 'x' || peek(lex) == 'X') {
            /* Hexadecimal */
            advance(lex);
            while (!is_at_end(lex) && isxdigit(peek(lex))) {
                advance(lex);
            }
        } else if (isdigit(peek(lex))) {
            /* Octal */
            while (!is_at_end(lex) && peek(lex) >= '0' && peek(lex) <= '7') {
                advance(lex);
            }
        }
    } else {
        /* Decimal */
        while (!is_at_end(lex) && isdigit(peek(lex))) {
            advance(lex);
        }
    }
    
    /* Check for decimal point */
    if (peek(lex) == '.' && isdigit(peek_next(lex))) {
        is_float = 1;
        advance(lex); /* consume '.' */
        while (!is_at_end(lex) && isdigit(peek(lex))) {
            advance(lex);
        }
    }
    
    /* Check for exponent */
    if (peek(lex) == 'e' || peek(lex) == 'E') {
        is_float = 1;
        advance(lex);
        if (peek(lex) == '+' || peek(lex) == '-') {
            advance(lex);
        }
        while (!is_at_end(lex) && isdigit(peek(lex))) {
            advance(lex);
        }
    }
    
    /* Check for float suffix */
    if (peek(lex) == 'f' || peek(lex) == 'F' || peek(lex) == 'l' || peek(lex) == 'L') {
        if (is_float || peek(lex) == 'f' || peek(lex) == 'F') {
            is_float = 1;
        }
        advance(lex);
    }
    
    /* Check for integer suffix (u, l, ul, ll, ull) */
    if (!is_float) {
        if (peek(lex) == 'u' || peek(lex) == 'U') {
            advance(lex);
        }
        if (peek(lex) == 'l' || peek(lex) == 'L') {
            advance(lex);
            if (peek(lex) == 'l' || peek(lex) == 'L') {
                advance(lex);
            }
        }
    }
    
    int length = lex->pos - start_pos;
    if (length > 255) length = 255;
    
    char lexeme[256];
    strncpy(lexeme, lex->source + start_pos, length);
    lexeme[length] = '\0';
    
    add_token(lex, is_float ? TOKEN_FLOAT_LITERAL : TOKEN_INTEGER_LITERAL, 
              lexeme, start_line, start_col);
}

/* Scan a string literal */
static void scan_string(Lexer* lex) {
    int start_line = lex->line;
    int start_col = lex->column;
    int start_pos = lex->pos;
    
    advance(lex); /* consume opening " */
    
    while (!is_at_end(lex) && peek(lex) != '"') {
        if (peek(lex) == '\\' && !is_at_end(lex)) {
            advance(lex); /* consume backslash */
            if (!is_at_end(lex)) {
                advance(lex); /* consume escaped character */
            }
        } else if (peek(lex) == '\n') {
            add_error(lex, "Unterminated string literal", start_line, start_col);
            break;
        } else {
            advance(lex);
        }
    }
    
    if (is_at_end(lex)) {
        add_error(lex, "Unterminated string literal", start_line, start_col);
    } else {
        advance(lex); /* consume closing " */
    }
    
    int length = lex->pos - start_pos;
    if (length > 255) length = 255;
    
    char lexeme[256];
    strncpy(lexeme, lex->source + start_pos, length);
    lexeme[length] = '\0';
    
    add_token(lex, TOKEN_STRING_LITERAL, lexeme, start_line, start_col);
}

/* Scan a character literal */
static void scan_char(Lexer* lex) {
    int start_line = lex->line;
    int start_col = lex->column;
    int start_pos = lex->pos;
    
    advance(lex); /* consume opening ' */
    
    while (!is_at_end(lex) && peek(lex) != '\'') {
        if (peek(lex) == '\\' && !is_at_end(lex)) {
            advance(lex); /* consume backslash */
            if (!is_at_end(lex)) {
                advance(lex); /* consume escaped character */
            }
        } else if (peek(lex) == '\n') {
            add_error(lex, "Unterminated character literal", start_line, start_col);
            break;
        } else {
            advance(lex);
        }
    }
    
    if (is_at_end(lex)) {
        add_error(lex, "Unterminated character literal", start_line, start_col);
    } else {
        advance(lex); /* consume closing ' */
    }
    
    int length = lex->pos - start_pos;
    if (length > 255) length = 255;
    
    char lexeme[256];
    strncpy(lexeme, lex->source + start_pos, length);
    lexeme[length] = '\0';
    
    add_token(lex, TOKEN_CHAR_LITERAL, lexeme, start_line, start_col);
}

/* Scan a single-line comment */
static void scan_single_line_comment(Lexer* lex) {
    int start_line = lex->line;
    int start_col = lex->column;
    int start_pos = lex->pos;
    
    advance(lex); /* consume first / */
    advance(lex); /* consume second / */
    
    while (!is_at_end(lex) && peek(lex) != '\n') {
        advance(lex);
    }
    
    int length = lex->pos - start_pos;
    if (length > 255) length = 255;
    
    char lexeme[256];
    strncpy(lexeme, lex->source + start_pos, length);
    lexeme[length] = '\0';
    
    add_token(lex, TOKEN_COMMENT, lexeme, start_line, start_col);
}

/* Scan a multi-line comment */
static void scan_multi_line_comment(Lexer* lex) {
    int start_line = lex->line;
    int start_col = lex->column;
    int start_pos = lex->pos;
    
    advance(lex); /* consume / */
    advance(lex); /* consume * */
    
    while (!is_at_end(lex)) {
        if (peek(lex) == '*' && peek_next(lex) == '/') {
            advance(lex); /* consume * */
            advance(lex); /* consume / */
            break;
        }
        advance(lex);
    }
    
    if (is_at_end(lex)) {
        add_error(lex, "Unterminated multi-line comment", start_line, start_col);
    }
    
    int length = lex->pos - start_pos;
    if (length > 255) length = 255;
    
    char lexeme[256];
    strncpy(lexeme, lex->source + start_pos, length);
    lexeme[length] = '\0';
    
    add_token(lex, TOKEN_COMMENT, lexeme, start_line, start_col);
}

/* Scan a preprocessor directive */
static void scan_preprocessor(Lexer* lex) {
    int start_line = lex->line;
    int start_col = lex->column;
    int start_pos = lex->pos;
    
    advance(lex); /* consume # */
    
    /* Skip whitespace after # */
    while (!is_at_end(lex) && (peek(lex) == ' ' || peek(lex) == '\t')) {
        advance(lex);
    }
    
    /* Continue until end of line (handling line continuation with \) */
    while (!is_at_end(lex)) {
        if (peek(lex) == '\n') {
            /* Check if previous char was backslash (line continuation) */
            if (lex->pos > 0 && lex->source[lex->pos - 1] == '\\') {
                advance(lex);
            } else {
                break;
            }
        } else {
            advance(lex);
        }
    }
    
    int length = lex->pos - start_pos;
    if (length > 255) length = 255;
    
    char lexeme[256];
    strncpy(lexeme, lex->source + start_pos, length);
    lexeme[length] = '\0';
    
    add_token(lex, TOKEN_PREPROCESSOR, lexeme, start_line, start_col);
}

/* Match a two-character operator */
static int match_two_char_op(Lexer* lex, char expected) {
    if (is_at_end(lex)) return 0;
    if (peek_next(lex) != expected) return 0;
    return 1;
}

/* Scan a single token */
static void scan_token(Lexer* lex) {
    skip_whitespace(lex);
    
    if (is_at_end(lex)) return;
    
    int start_line = lex->line;
    int start_col = lex->column;
    char c = peek(lex);
    
    /* Identifier or keyword */
    if (isalpha(c) || c == '_') {
        scan_identifier(lex);
        return;
    }
    
    /* Number */
    if (isdigit(c)) {
        scan_number(lex);
        return;
    }
    
    /* String literal */
    if (c == '"') {
        scan_string(lex);
        return;
    }
    
    /* Character literal */
    if (c == '\'') {
        scan_char(lex);
        return;
    }
    
    /* Preprocessor directive */
    if (c == '#') {
        scan_preprocessor(lex);
        return;
    }
    
    /* Comments and division operator */
    if (c == '/') {
        if (peek_next(lex) == '/') {
            scan_single_line_comment(lex);
            return;
        } else if (peek_next(lex) == '*') {
            scan_multi_line_comment(lex);
            return;
        }
    }
    
    /* Operators and punctuation */
    advance(lex);
    
    switch (c) {
        /* Single character operators that might be part of multi-char operators */
        case '+':
            if (peek(lex) == '+') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, "++", start_line, start_col);
            } else if (peek(lex) == '=') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, "+=", start_line, start_col);
            } else {
                add_token(lex, TOKEN_OPERATOR, "+", start_line, start_col);
            }
            break;
            
        case '-':
            if (peek(lex) == '-') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, "--", start_line, start_col);
            } else if (peek(lex) == '=') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, "-=", start_line, start_col);
            } else if (peek(lex) == '>') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, "->", start_line, start_col);
            } else {
                add_token(lex, TOKEN_OPERATOR, "-", start_line, start_col);
            }
            break;
            
        case '*':
            if (peek(lex) == '=') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, "*=", start_line, start_col);
            } else {
                add_token(lex, TOKEN_OPERATOR, "*", start_line, start_col);
            }
            break;
            
        case '/':
            if (peek(lex) == '=') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, "/=", start_line, start_col);
            } else {
                add_token(lex, TOKEN_OPERATOR, "/", start_line, start_col);
            }
            break;
            
        case '%':
            if (peek(lex) == '=') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, "%=", start_line, start_col);
            } else {
                add_token(lex, TOKEN_OPERATOR, "%", start_line, start_col);
            }
            break;
            
        case '=':
            if (peek(lex) == '=') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, "==", start_line, start_col);
            } else {
                add_token(lex, TOKEN_OPERATOR, "=", start_line, start_col);
            }
            break;
            
        case '!':
            if (peek(lex) == '=') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, "!=", start_line, start_col);
            } else {
                add_token(lex, TOKEN_OPERATOR, "!", start_line, start_col);
            }
            break;
            
        case '<':
            if (peek(lex) == '=') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, "<=", start_line, start_col);
            } else if (peek(lex) == '<') {
                advance(lex);
                if (peek(lex) == '=') {
                    advance(lex);
                    add_token(lex, TOKEN_OPERATOR, "<<=", start_line, start_col);
                } else {
                    add_token(lex, TOKEN_OPERATOR, "<<", start_line, start_col);
                }
            } else {
                add_token(lex, TOKEN_OPERATOR, "<", start_line, start_col);
            }
            break;
            
        case '>':
            if (peek(lex) == '=') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, ">=", start_line, start_col);
            } else if (peek(lex) == '>') {
                advance(lex);
                if (peek(lex) == '=') {
                    advance(lex);
                    add_token(lex, TOKEN_OPERATOR, ">>=", start_line, start_col);
                } else {
                    add_token(lex, TOKEN_OPERATOR, ">>", start_line, start_col);
                }
            } else {
                add_token(lex, TOKEN_OPERATOR, ">", start_line, start_col);
            }
            break;
            
        case '&':
            if (peek(lex) == '&') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, "&&", start_line, start_col);
            } else if (peek(lex) == '=') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, "&=", start_line, start_col);
            } else {
                add_token(lex, TOKEN_OPERATOR, "&", start_line, start_col);
            }
            break;
            
        case '|':
            if (peek(lex) == '|') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, "||", start_line, start_col);
            } else if (peek(lex) == '=') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, "|=", start_line, start_col);
            } else {
                add_token(lex, TOKEN_OPERATOR, "|", start_line, start_col);
            }
            break;
            
        case '^':
            if (peek(lex) == '=') {
                advance(lex);
                add_token(lex, TOKEN_OPERATOR, "^=", start_line, start_col);
            } else {
                add_token(lex, TOKEN_OPERATOR, "^", start_line, start_col);
            }
            break;
            
        case '~':
            add_token(lex, TOKEN_OPERATOR, "~", start_line, start_col);
            break;
            
        case '.':
            /* Check for ... (ellipsis) */
            if (peek(lex) == '.' && peek_next(lex) == '.') {
                advance(lex);
                advance(lex);
                add_token(lex, TOKEN_PUNCTUATION, "...", start_line, start_col);
            } else {
                add_token(lex, TOKEN_OPERATOR, ".", start_line, start_col);
            }
            break;
            
        case '?':
            add_token(lex, TOKEN_OPERATOR, "?", start_line, start_col);
            break;
            
        /* Punctuation */
        case '(':
            add_token(lex, TOKEN_PUNCTUATION, "(", start_line, start_col);
            break;
        case ')':
            add_token(lex, TOKEN_PUNCTUATION, ")", start_line, start_col);
            break;
        case '{':
            add_token(lex, TOKEN_PUNCTUATION, "{", start_line, start_col);
            break;
        case '}':
            add_token(lex, TOKEN_PUNCTUATION, "}", start_line, start_col);
            break;
        case '[':
            add_token(lex, TOKEN_PUNCTUATION, "[", start_line, start_col);
            break;
        case ']':
            add_token(lex, TOKEN_PUNCTUATION, "]", start_line, start_col);
            break;
        case ';':
            add_token(lex, TOKEN_PUNCTUATION, ";", start_line, start_col);
            break;
        case ',':
            add_token(lex, TOKEN_PUNCTUATION, ",", start_line, start_col);
            break;
        case ':':
            add_token(lex, TOKEN_PUNCTUATION, ":", start_line, start_col);
            break;
            
        default:
            /* Unknown character */
            {
                char unknown[2] = {c, '\0'};
                add_token(lex, TOKEN_UNKNOWN, unknown, start_line, start_col);
                add_error(lex, "Unknown character", start_line, start_col);
            }
            break;
    }
}

/* Main tokenize function */
Token* tokenize(const char* source, int* count) {
    Lexer lex;
    init_lexer(&lex, source);
    
    while (!is_at_end(&lex)) {
        scan_token(&lex);
    }
    
    /* Add EOF token */
    add_token(&lex, TOKEN_EOF, "", lex.line, lex.column);
    
    *count = lex.token_count;
    
    /* Free errors since we're not returning them in this function */
    free(lex.errors);
    
    return lex.tokens;
}

/* Tokenize with error reporting */
LexerResult tokenize_with_errors(const char* source) {
    Lexer lex;
    init_lexer(&lex, source);
    
    while (!is_at_end(&lex)) {
        scan_token(&lex);
    }
    
    /* Add EOF token */
    add_token(&lex, TOKEN_EOF, "", lex.line, lex.column);
    
    LexerResult result;
    result.tokens = lex.tokens;
    result.token_count = lex.token_count;
    result.errors = lex.errors;
    result.error_count = lex.error_count;
    
    return result;
}

/* Convert token type to string */
const char* token_type_to_string(TokenType t) {
    switch (t) {
        case TOKEN_KEYWORD: return "KEYWORD";
        case TOKEN_IDENTIFIER: return "IDENTIFIER";
        case TOKEN_INTEGER_LITERAL: return "INTEGER_LITERAL";
        case TOKEN_FLOAT_LITERAL: return "FLOAT_LITERAL";
        case TOKEN_STRING_LITERAL: return "STRING_LITERAL";
        case TOKEN_CHAR_LITERAL: return "CHAR_LITERAL";
        case TOKEN_OPERATOR: return "OPERATOR";
        case TOKEN_PUNCTUATION: return "PUNCTUATION";
        case TOKEN_COMMENT: return "COMMENT";
        case TOKEN_PREPROCESSOR: return "PREPROCESSOR";
        case TOKEN_UNKNOWN: return "UNKNOWN";
        case TOKEN_EOF: return "EOF";
        default: return "UNKNOWN";
    }
}

/* Free tokens array */
void free_tokens(Token* tokens) {
    if (tokens) {
        free(tokens);
    }
}

/* Free lexer result */
void free_lexer_result(LexerResult* result) {
    if (result) {
        if (result->tokens) {
            free(result->tokens);
            result->tokens = NULL;
        }
        if (result->errors) {
            free(result->errors);
            result->errors = NULL;
        }
        result->token_count = 0;
        result->error_count = 0;
    }
}
