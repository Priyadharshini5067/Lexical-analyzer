#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define TOKEN_SIZE 100

/* Check special characters */
int is_special_character(int ch)
{
    return ch != EOF && ch != '\0' &&
           strchr("(){}[];,", ch) != NULL;
}

/* Check arithmetic and logical operators */
int is_operator(int ch)
{
    return ch != EOF && ch != '\0' &&
           strchr("+-*/=<>%!&|", ch) != NULL;
}

/* Check two-character operators */
int is_double_operator(int first, int second)
{
    if (second == '=')
    {
        return first != EOF && first != '\0' &&
               strchr("=!<>+-*/%", first) != NULL;
    }

    return first == second &&
           (first == '+' || first == '-' ||
            first == '&' || first == '|');
}

/* Check C keywords */
int is_keyword(char token[])
{
    static const char *const keywords[] =
    {
        "auto", "break", "case", "char", "const",
        "continue", "default", "do", "double", "else",
        "enum", "extern", "float", "for", "goto",
        "if", "int", "long", "register", "return",
        "short", "signed", "sizeof", "static", "struct",
        "switch", "typedef", "union", "unsigned", "void",
        "volatile", "while"
    };

    size_t count = sizeof(keywords) / sizeof(keywords[0]);

    for (size_t index = 0; index < count; index++)
    {
        if (strcmp(token, keywords[index]) == 0)
        {
            return 1;
        }
    }

    return 0;
}

/* Validate hexadecimal numbers */
static int is_hexadecimal(const char *token)
{
    token += 2;

    if (*token == '\0')
    {
        return 0;
    }

    for (; *token; token++)
    {
        if (!isxdigit((unsigned char)*token))
        {
            return 0;
        }
    }

    return 1;
}

/* Check numeric constants */
int is_number(char token[])
{
    int decimal_point = 0;
    int digit_found = 0;

    if (token[0] == '0' &&
        (token[1] == 'x' || token[1] == 'X'))
    {
        return is_hexadecimal(token);
    }

    for (char *ptr = token; *ptr; ptr++)
    {
        if (isdigit((unsigned char)*ptr))
        {
            digit_found = 1;
        }
        else if (*ptr == '.' && !decimal_point)
        {
            decimal_point = 1;
        }
        else
        {
            return 0;
        }
    }

    return digit_found;
}

/* Check character constants */
int is_character_constant(char token[])
{
    size_t length = strlen(token);

    if (length != 3 && length != 4)
    {
        return 0;
    }

    if (token[0] != '\'' ||
        token[length - 1] != '\'')
    {
        return 0;
    }

    if (length == 3)
    {
        return token[1] != '\\' &&
               token[1] != '\'';
    }

    return token[1] == '\\';
}

/* Check string constants */
int is_string_constant(char token[])
{
    size_t length = strlen(token);

    return length >= 2 &&
           token[0] == '"' &&
           token[length - 1] == '"';
}

/* Check valid identifiers */
int is_identifier(char token[])
{
    if (!isalpha((unsigned char)token[0]) &&
        token[0] != '_')
    {
        return 0;
    }

    for (char *ptr = token + 1; *ptr; ptr++)
    {
        if (!isalnum((unsigned char)*ptr) &&
            *ptr != '_')
        {
            return 0;
        }
    }

    return 1;
}

/* Identify and display token category */
void print_token(char token[])
{
    const char *category;

    if (token[0] == '\0')
    {
        return;
    }

    if (is_keyword(token))
    {
        category = "Keyword";
    }
    else if (is_number(token))
    {
        category = "Numeric Constant";
    }
    else if (is_character_constant(token))
    {
        category = "Character Constant";
    }
    else if (is_string_constant(token))
    {
        category = "String Constant";
    }
    else if (is_identifier(token))
    {
        category = "Identifier";
    }
    else
    {
        category = "Invalid Token";
    }

    printf("%s: %s\n", category, token);
}

/* Safely append a character to the token */
static void append_character(char token[],
                             int *length, int ch)
{
    if (*length >= TOKEN_SIZE - 1)
    {
        fprintf(stderr, "Error: Token is too long\n");
        exit(EXIT_FAILURE);
    }

    token[*length] = (char)ch;

    (*length)++;

    token[*length] = '\0';
}

/* Display the accumulated token and reset buffer */
static void flush_token(char token[], int *length)
{
    if (*length > 0)
    {
        token[*length] = '\0';

        print_token(token);

        *length = 0;
        token[0] = '\0';
    }
}

/* Read a preprocessor directive */
static void read_preprocessor(FILE *fp)
{
    char token[TOKEN_SIZE] = "";
    int length = 0;
    int ch;

    append_character(token, &length, '#');

    while ((ch = fgetc(fp)) != EOF && ch != '\n')
    {
        append_character(token, &length, ch);
    }

    printf("Preprocessor Directive: %s\n", token);
}

/* Read string and character literals */
static void read_literal(FILE *fp, int quote)
{
    char token[TOKEN_SIZE] = "";
    int length = 0;
    int escaped = 0;
    int closed = 0;
    int ch;

    append_character(token, &length, quote);

    while ((ch = fgetc(fp)) != EOF)
    {
        if (ch == '\n')
        {
            ungetc(ch, fp);
            break;
        }

        append_character(token, &length, ch);

        if (escaped)
        {
            escaped = 0;
        }
        else if (ch == '\\')
        {
            escaped = 1;
        }
        else if (ch == quote)
        {
            closed = 1;
            break;
        }
    }

    if (closed)
    {
        print_token(token);
    }
    else
    {
        printf("Invalid Token: %s\n", token);
    }
}

/* Skip single-line comments */
static void skip_single_comment(FILE *fp)
{
    int ch;

    while ((ch = fgetc(fp)) != EOF && ch != '\n')
    {
        /* Ignore comment characters */
    }
}

/* Skip multi-line comments */
static void skip_multi_comment(FILE *fp,
                               int *line_start)
{
    int previous = 0;
    int current;

    while ((current = fgetc(fp)) != EOF)
    {
        if (current == '\n')
        {
            *line_start = 1;
        }

        if (previous == '*' && current == '/')
        {
            return;
        }

        previous = current;
    }

    fprintf(stderr, "Error: Unterminated comment\n");
}

/* Process operators and comments */
static void process_operator(FILE *fp, int ch,
                             int *line_start)
{
    int next = fgetc(fp);

    if (ch == '/' && next == '/')
    {
        skip_single_comment(fp);

        *line_start = 1;
    }
    else if (ch == '/' && next == '*')
    {
        skip_multi_comment(fp, line_start);
    }
    else if (is_double_operator(ch, next))
    {
        printf("Token: %c%c\n", ch, next);

        *line_start = 0;
    }
    else
    {
        printf("Token: %c\n", ch);

        *line_start = 0;

        if (next != EOF)
        {
            ungetc(next, fp);
        }
    }
}

/* Main lexical analysis function */
static void analyze_source(FILE *fp)
{
    char token[TOKEN_SIZE] = "";

    int length = 0;
    int line_start = 1;
    int ch;

    while ((ch = fgetc(fp)) != EOF)
    {
        /* Handle whitespace */
        if (isspace((unsigned char)ch))
        {
            flush_token(token, &length);

            if (ch == '\n')
            {
                line_start = 1;
            }

            continue;
        }

        /* Handle preprocessor directives */
        if (line_start && ch == '#')
        {
            flush_token(token, &length);

            read_preprocessor(fp);

            line_start = 1;
        }

        /* Handle string and character constants */
        else if (ch == '"' || ch == '\'')
        {
            flush_token(token, &length);

            read_literal(fp, ch);

            line_start = 0;
        }

        /* Handle special characters */
        else if (is_special_character(ch))
        {
            flush_token(token, &length);

            printf("Token: %c\n", ch);

            line_start = 0;
        }

        /* Handle operators and comments */
        else if (is_operator(ch))
        {
            flush_token(token, &length);

            process_operator(fp, ch, &line_start);
        }

        /* Collect normal token characters */
        else
        {
            append_character(token, &length, ch);

            line_start = 0;
        }
    }

    flush_token(token, &length);
}

/* Main function */
int main(void)
{
    FILE *fp = fopen("input.c", "r");

    if (fp == NULL)
    {
        printf("File opening failed\n");

        return EXIT_FAILURE;
    }

    analyze_source(fp);

    int status = ferror(fp) ? EXIT_FAILURE : EXIT_SUCCESS;

    fclose(fp);

    return status;
}