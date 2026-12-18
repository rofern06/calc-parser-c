/*
 * calc - an arithmetic expression calculator in C.
 *
 * It evaluates expressions such as:   2 + 3 * (4 - 1)   or   -7 % 3
 * using a recursive descent parser. The grammar is:
 *
 *   expression := term   { ('+' | '-') term }
 *   term       := factor { ('*' | '/' | '%') factor }
 *   factor     := ('-' | '+') factor | power
 *   power      := primary [ '^' factor ]   (right-associative)
 *   primary    := '(' expression ')'
 *               | number
 *               | variable          (x, ans, pi, e)
 *               | function '(' expression ')'   (sqrt, abs, floor, ceil)
 *
 * So -2^2 = -(2^2) = -4, 2^-2 = 0.25 and 2^3^2 = 2^(3^2) = 512.
 *
 * A line may also assign:   x = 3 + 4   (ans holds the last result)
 *
 * Because expression calls term and term calls factor, '*' binds tighter
 * than '+', and parentheses override everything: precedence falls out of
 * the structure of the grammar, with no explicit priority table.
 *
 * Usage:
 *   ./calc "2 + 3 * 4"     evaluate one expression
 *   ./calc                 interactive mode (Ctrl-D or "quit" to exit)
 */

#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Parser state: where we are in the input, and whether an error occurred. */
typedef struct {
    const char *p;      /* next character to read */
    const char *error;  /* error message, or NULL if all is well */
} Parser;

/* Variable table: simple linear search, plenty for a calculator. */
#define MAX_VARIABLES 64
typedef struct {
    char name[32];
    double value;
} Variable;
static Variable variables[MAX_VARIABLES];
static int variable_count = 0;

static int find_variable(const char *name)
{
    for (int i = 0; i < variable_count; i++)
        if (strcmp(variables[i].name, name) == 0)
            return i;
    return -1;
}

static void set_variable(const char *name, double value)
{
    int i = find_variable(name);
    if (i < 0 && variable_count < MAX_VARIABLES) {
        i = variable_count++;
        strncpy(variables[i].name, name, sizeof variables[i].name - 1);
        variables[i].name[sizeof variables[i].name - 1] = '\0';
    }
    if (i >= 0)
        variables[i].value = value;
}

static double parse_expression(Parser *parser);

static void skip_spaces(Parser *parser)
{
    while (*parser->p == ' ' || *parser->p == '\t')
        parser->p++;
}

/* primary := '(' expression ')' | number | variable | function */
static double parse_primary(Parser *parser)
{
    skip_spaces(parser);

    if (*parser->p == '(') {
        parser->p++; /* consume '(' */
        double value = parse_expression(parser);
        skip_spaces(parser);
        if (*parser->p != ')') {
            if (parser->error == NULL)
                parser->error = "expected ')'";
            return 0;
        }
        parser->p++; /* consume ')' */
        return value;
    }

    if (isalpha((unsigned char)*parser->p) || *parser->p == '_') {
        char name[32];
        size_t i = 0;
        while (isalnum((unsigned char)*parser->p) || *parser->p == '_') {
            if (i < sizeof name - 1)
                name[i++] = *parser->p;
            parser->p++;
        }
        name[i] = '\0';
        skip_spaces(parser);
        if (*parser->p == '(') {
            /* Function call: sqrt(x), abs(x), floor(x), ceil(x) */
            parser->p++;
            double arg = parse_expression(parser);
            skip_spaces(parser);
            if (*parser->p != ')') {
                if (parser->error == NULL)
                    parser->error = "expected ')' after function argument";
                return 0;
            }
            parser->p++;
            if (strcmp(name, "sqrt") == 0) {
                if (arg < 0) {
                    if (parser->error == NULL)
                        parser->error = "sqrt of a negative number";
                    return 0;
                }
                return sqrt(arg);
            }
            if (strcmp(name, "abs") == 0)
                return fabs(arg);
            if (strcmp(name, "floor") == 0)
                return floor(arg);
            if (strcmp(name, "ceil") == 0)
                return ceil(arg);
            static char fmessage[64];
            snprintf(fmessage, sizeof fmessage, "unknown function: %s", name);
            if (parser->error == NULL)
                parser->error = fmessage;
            return 0;
        }
        if (strcmp(name, "pi") == 0)
            return 3.141592653589793;
        if (strcmp(name, "e") == 0)
            return 2.718281828459045;
        int idx = find_variable(name);
        if (idx < 0) {
            static char message[64];
            snprintf(message, sizeof message, "undefined variable: %s", name);
            if (parser->error == NULL)
                parser->error = message;
            return 0;
        }
        return variables[idx].value;
    }

    /* Anything else must be a number. strtod does the hard work and
     * tells us where the number ends. */
    char *end;
    double value = strtod(parser->p, &end);
    if (end == parser->p) {
        if (parser->error == NULL)
            parser->error = "expected a number";
        return 0;
    }
    parser->p = end;
    return value;
}

/* power := primary [ '^' factor ]
 * Recursing into factor (not primary) on the right makes ^ associate
 * to the right and lets the exponent carry a sign: 2^-2. */
static double parse_factor(Parser *parser);

static double parse_power(Parser *parser)
{
    double base = parse_primary(parser);
    skip_spaces(parser);
    if (*parser->p != '^')
        return base;
    parser->p++;
    double exponent = parse_factor(parser);
    if (parser->error != NULL)
        return 0;
    return pow(base, exponent);
}

/* factor := ('-' | '+') factor | power
 * Unary sign sits above power, so -2^2 means -(2^2). */
static double parse_factor(Parser *parser)
{
    skip_spaces(parser);
    if (*parser->p == '-' || *parser->p == '+') {
        char sign = *parser->p++;
        double value = parse_factor(parser);
        return sign == '-' ? -value : value;
    }
    return parse_power(parser);
}

/* term := factor { ('*' | '/' | '%') factor } */
static double parse_term(Parser *parser)
{
    double value = parse_factor(parser);

    for (;;) {
        skip_spaces(parser);
        char op = *parser->p;
        if (op != '*' && op != '/' && op != '%')
            return value;
        parser->p++;

        double rhs = parse_factor(parser);
        if (parser->error != NULL)
            return 0;

        if (op == '*') {
            value *= rhs;
        } else if (rhs == 0) {
            parser->error = op == '/' ? "division by zero"
                                       : "modulo by zero";
            return 0;
        } else if (op == '/') {
            value /= rhs;
        } else {
            value = fmod(value, rhs);
        }
    }
}

/* expression := term { ('+' | '-') term } */
static double parse_expression(Parser *parser)
{
    double value = parse_term(parser);

    for (;;) {
        skip_spaces(parser);
        char op = *parser->p;
        if (op != '+' && op != '-')
            return value;
        parser->p++;

        double rhs = parse_term(parser);
        if (parser->error != NULL)
            return 0;
        value = op == '+' ? value + rhs : value - rhs;
    }
}

/* Evaluate a whole string. Returns 1 on success, 0 on error. */
static int evaluate(const char *input, double *result, const char **error)
{
    Parser parser = {input, NULL};

    /* Assignment?  name = expression   (lookahead, backtrack if not) */
    const char *save = parser.p;
    skip_spaces(&parser);
    char assign_name[32] = "";
    if (isalpha((unsigned char)*parser.p) || *parser.p == '_') {
        size_t i = 0;
        while (isalnum((unsigned char)*parser.p) || *parser.p == '_') {
            if (i < sizeof assign_name - 1)
                assign_name[i++] = *parser.p;
            parser.p++;
        }
        assign_name[i] = '\0';
        skip_spaces(&parser);
        if (*parser.p != '=')
            assign_name[0] = '\0'; /* not an assignment after all */
        else
            parser.p++; /* consume '=' */
    }
    if (assign_name[0] == '\0')
        parser.p = save;

    double value = parse_expression(&parser);
    skip_spaces(&parser);

    if (parser.error == NULL && *parser.p != '\0')
        parser.error = "unexpected trailing characters";
    if (parser.error != NULL) {
        *error = parser.error;
        return 0;
    }
    if (assign_name[0] != '\0')
        set_variable(assign_name, value);
    set_variable("ans", value);
    *result = value;
    return 1;
}

static int run_one(const char *input)
{
    double result;
    const char *error;
    if (!evaluate(input, &result, &error)) {
        fprintf(stderr, "error: %s\n", error);
        return 1;
    }
    /* %g prints 14 instead of 14.000000, but keeps decimals when needed. */
    printf("%g\n", result);
    return 0;
}

int main(int argc, char **argv)
{
    set_variable("ans", 0);
    if (argc > 1) {
        /* Join all arguments so ./calc 2 + 3 works without quotes. */
        size_t len = 0;
        for (int i = 1; i < argc; i++)
            len += strlen(argv[i]) + 1;
        char *input = malloc(len + 1);
        if (input == NULL)
            return 1;
        input[0] = '\0';
        for (int i = 1; i < argc; i++) {
            strcat(input, argv[i]);
            strcat(input, " ");
        }
        int status = run_one(input);
        free(input);
        return status;
    }

    /* Interactive mode: one expression per line. */
    char *line = NULL;
    size_t cap = 0;
    for (;;) {
        if (isatty(STDIN_FILENO)) {
            printf("calc> ");
            fflush(stdout);
        }
        if (getline(&line, &cap, stdin) < 0)
            break;
        line[strcspn(line, "\n")] = '\0';
        if (strcmp(line, "quit") == 0 || strcmp(line, "exit") == 0)
            break;
        if (line[0] != '\0')
            run_one(line);
    }
    free(line);
    return 0;
}
