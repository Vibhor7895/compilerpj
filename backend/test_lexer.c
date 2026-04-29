/*
 * test_lexer.c - Test program for the C Lexical Analyser
 * Tokenizes a hardcoded C snippet and prints tokens to stdout
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"

/* Test case structure */
typedef struct {
    const char *name;
    const char *code;
} TestCase;

/* Print a horizontal separator */
static void print_separator(void) {
    printf("------------------------------------------------------------\n");
}

/* Print token information */
static void print_token(int index, Token *t) {
    printf("| %4d | %-18s | %-20s | %4d | %4d |\n",
           index, token_type_to_string(t->type), t->lexeme, t->line, t->column);
}

/* Run a single test case */
static void run_test(const char *name, const char *code) {
    printf("\n");
    print_separator();
    printf("TEST: %s\n", name);
    print_separator();
    printf("Input code:\n%s\n", code);
    print_separator();
    
    LexerResult result = tokenize_with_errors(code);
    
    printf("|  #   | Type               | Lexeme               | Line | Col  |\n");
    print_separator();
    
    int display_count = 0;
    for (int i = 0; i < result.token_count; i++) {
        if (result.tokens[i].type != TOKEN_EOF) {
            print_token(++display_count, &result.tokens[i]);
        }
    }
    
    print_separator();
    printf("Total tokens: %d\n", display_count);
    
    /* Print errors if any */
    if (result.error_count > 0) {
        printf("\nErrors found: %d\n", result.error_count);
        for (int i = 0; i < result.error_count; i++) {
            printf("  - Line %d, Col %d: %s\n",
                   result.errors[i].line,
                   result.errors[i].column,
                   result.errors[i].message);
        }
    }
    
    /* Count tokens by type */
    int counts[12] = {0};
    for (int i = 0; i < result.token_count; i++) {
        if (result.tokens[i].type < 12) {
            counts[result.tokens[i].type]++;
        }
    }
    
    printf("\nToken breakdown:\n");
    const char *type_names[] = {
        "KEYWORD", "IDENTIFIER", "INTEGER_LITERAL", "FLOAT_LITERAL",
        "STRING_LITERAL", "CHAR_LITERAL", "OPERATOR", "PUNCTUATION",
        "COMMENT", "PREPROCESSOR", "UNKNOWN", "EOF"
    };
    for (int i = 0; i < 11; i++) {
        if (counts[i] > 0) {
            printf("  %-18s: %d\n", type_names[i], counts[i]);
        }
    }
    
    free_lexer_result(&result);
}

int main(void) {
    printf("=============================================================\n");
    printf("           C LEXICAL ANALYSER - TEST SUITE\n");
    printf("=============================================================\n");
    
    /* Test 1: Hello World */
    run_test("Hello World Program",
        "#include <stdio.h>\n"
        "\n"
        "int main() {\n"
        "    printf(\"Hello, World!\\n\");\n"
        "    return 0;\n"
        "}\n"
    );
    
    /* Test 2: Variables and Operators */
    run_test("Variables and Operators",
        "int x = 42;\n"
        "float y = 3.14;\n"
        "int z = x + y * 2;\n"
        "if (x >= 10 && y <= 5.0) {\n"
        "    z++;\n"
        "}\n"
    );
    
    /* Test 3: Comments */
    run_test("Comments",
        "// This is a single-line comment\n"
        "int a = 5; // inline comment\n"
        "/* This is a\n"
        "   multi-line\n"
        "   comment */\n"
        "int b = 10;\n"
    );
    
    /* Test 4: All Operators */
    run_test("Operators",
        "a + b - c * d / e % f\n"
        "x = y == z != w\n"
        "p < q > r <= s >= t\n"
        "u && v || !w\n"
        "m & n | o ^ ~p\n"
        "i << j >> k\n"
        "++a --b\n"
        "c += d -= e *= f /= g %= h\n"
        "ptr->member obj.field\n"
    );
    
    /* Test 5: Number Literals */
    run_test("Number Literals",
        "int dec = 42;\n"
        "int hex = 0x1A2B;\n"
        "int oct = 0755;\n"
        "long l = 123L;\n"
        "unsigned u = 456U;\n"
        "unsigned long ul = 789UL;\n"
        "float f = 3.14f;\n"
        "double d = 2.718281828;\n"
        "double e = 1.0e-10;\n"
        "double E = 2.5E+5;\n"
    );
    
    /* Test 6: String and Char Literals */
    run_test("String and Char Literals",
        "char c = 'a';\n"
        "char newline = '\\n';\n"
        "char tab = '\\t';\n"
        "char *str = \"Hello, World!\";\n"
        "char *escaped = \"Line1\\nLine2\\tTabbed\";\n"
        "char *quoted = \"He said \\\"Hello\\\"\";\n"
    );
    
    /* Test 7: Keywords */
    run_test("Keywords",
        "auto break case char const continue default do\n"
        "double else enum extern float for goto if\n"
        "inline int long register restrict return short\n"
        "signed sizeof static struct switch typedef union\n"
        "unsigned void volatile while\n"
    );
    
    /* Test 8: Preprocessor Directives */
    run_test("Preprocessor Directives",
        "#include <stdio.h>\n"
        "#include \"myheader.h\"\n"
        "#define MAX 100\n"
        "#define SQUARE(x) ((x) * (x))\n"
        "#ifdef DEBUG\n"
        "#endif\n"
        "#ifndef GUARD\n"
        "#define GUARD\n"
        "#endif\n"
    );
    
    /* Test 9: Complex Function */
    run_test("Complex Function",
        "/* Binary search function */\n"
        "int binary_search(int arr[], int n, int target) {\n"
        "    int left = 0;\n"
        "    int right = n - 1;\n"
        "    \n"
        "    while (left <= right) {\n"
        "        int mid = left + (right - left) / 2;\n"
        "        \n"
        "        if (arr[mid] == target)\n"
        "            return mid;  // Found!\n"
        "        else if (arr[mid] < target)\n"
        "            left = mid + 1;\n"
        "        else\n"
        "            right = mid - 1;\n"
        "    }\n"
        "    \n"
        "    return -1;  // Not found\n"
        "}\n"
    );
    
    /* Test 10: Struct Definition */
    run_test("Struct Definition",
        "typedef struct {\n"
        "    int id;\n"
        "    char name[50];\n"
        "    float salary;\n"
        "    struct Employee *manager;\n"
        "} Employee;\n"
        "\n"
        "Employee* create_employee(int id, const char* name) {\n"
        "    Employee *emp = malloc(sizeof(Employee));\n"
        "    emp->id = id;\n"
        "    return emp;\n"
        "}\n"
    );
    
    printf("\n=============================================================\n");
    printf("                   ALL TESTS COMPLETED\n");
    printf("=============================================================\n");
    
    return 0;
}
