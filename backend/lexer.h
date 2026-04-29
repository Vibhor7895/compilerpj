/*
 * lexer.h - Lexical Analyser for C
 * Token definitions and function declarations
 */

#ifndef LEXER_H
#define LEXER_H

#include <stdlib.h>

/* Token type enumeration */
typedef enum {
    TOKEN_KEYWORD,
    TOKEN_IDENTIFIER,
    TOKEN_INTEGER_LITERAL,
    TOKEN_FLOAT_LITERAL,
    TOKEN_STRING_LITERAL,
    TOKEN_CHAR_LITERAL,
    TOKEN_OPERATOR,
    TOKEN_PUNCTUATION,
    TOKEN_COMMENT,
    TOKEN_PREPROCESSOR,
    TOKEN_UNKNOWN,
    TOKEN_EOF
} TokenType;

/* Token structure */
typedef struct {
    TokenType type;
    char lexeme[256];
    int line;
    int column;
} Token;

/* Error structure for lexer errors */
typedef struct {
    char message[256];
    int line;
    int column;
} LexerError;

/* Result structure containing tokens and errors */
typedef struct {
    Token* tokens;
    int token_count;
    LexerError* errors;
    int error_count;
} LexerResult;

/*
 * Tokenize the given C source code
 * @param source - The C source code string
 * @param count - Output parameter for the number of tokens
 * @return Array of tokens (caller must free with free_tokens)
 */
Token* tokenize(const char* source, int* count);

/*
 * Tokenize with error reporting
 * @param source - The C source code string
 * @return LexerResult containing tokens and errors
 */
LexerResult tokenize_with_errors(const char* source);

/*
 * Convert token type to string representation
 * @param t - The token type
 * @return String representation of the token type
 */
const char* token_type_to_string(TokenType t);

/*
 * Free the tokens array
 * @param tokens - The tokens array to free
 */
void free_tokens(Token* tokens);

/*
 * Free the lexer result
 * @param result - The result to free
 */
void free_lexer_result(LexerResult* result);

#endif /* LEXER_H */
