#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "lexical.h"
#include "keywords.h"

char *type[] = {
    "KEYWORDS", "IDENTIFIERS", "CONSTANTS",
    "OPERATORS", "SPECIAL_CHAR",
    "COMMENTS", "HEADER_FILE", "MACRO", "ERRORS", "END_OFFILE"
};

#define MAX_LEXEM 256

int line = 1;
char open_bracket[] = "({[";
char close_bracket[] = ")}]";
int bracket_count[3] = {0};
int last_open[3] = {0};

ErrEntry err_list[MAX_ERRORS];
int err_count = 0;

/* Records a lexical error with its line number */
void record_error(int line_num, const char *msg) {
    if (err_count < MAX_ERRORS) {
        err_list[err_count].line = line_num;
        snprintf(err_list[err_count].error, sizeof(err_list[err_count].error), "%s", msg);
        err_count++;
    }
}

/* Prints all recorded errors in a blue-bordered table with red error text */
void print_error_table(void) {
    if (err_count == 0) {
        return;
    }

    printf("\n" BLUE "+---------+------------------------------------------------------------------+\n" RESET);
    printf(BLUE "|" RESET " %-7s " BLUE "|" RESET " %-64s " BLUE "|\n" RESET, "Line No", "Error");
    printf(BLUE "+---------+------------------------------------------------------------------+\n" RESET);

    for (int i = 0; i < err_count; i++) {
        printf(BLUE "|" RESET " %-7d " BLUE "|" RESET RED " %-64s " RESET BLUE "|\n" RESET,
               err_list[i].line, err_list[i].error);
    }

    printf(BLUE "+---------+------------------------------------------------------------------+\n" RESET);
}

/* Reads one character from the file and tracks line numbers */
int get_char(FILE *fp) {
    int c = fgetc(fp);
    if (c == '\n') {
        line++;
    }
    return c;
}

/* Pushes a character back into the stream and restores line count if '\n' */
void put_back(FILE *fp, int c) {
    if (c != EOF) {
        if (c == '\n') {
            line--;
        }
        ungetc(c, fp);
    }
}

/* Tracks opening and closing brackets with line numbers */
void check_open(char c) {
    char msg[128];
    for (int i = 0; i < 3; i++) {
        if (c == open_bracket[i]) {
            bracket_count[i]++;
            last_open[i] = line;
        }
        if (c == close_bracket[i]) {
            if (bracket_count[i] == 0) {
                snprintf(msg, sizeof(msg), "'%c' mismatching with '%c'", c, open_bracket[i]);
                record_error(line, msg);
            } else {
                bracket_count[i]--;
            }
        }
    }
}

/* Checks for unclosed opening brackets at end of file */
void check_unclosed(void) {
    char msg[128];
    for (int i = 0; i < 3; i++) {
        if (bracket_count[i] > 0) {
            snprintf(msg, sizeof(msg), "'%c' closing bracket missing", open_bracket[i]);
            record_error(last_open[i], msg);
        }
    }
}

/* Checks if `first` and `next` form a valid two-character C operator */
int is_two_char_op(char first, int next) {
    if (next == EOF) {
        return 0;
    }
    char second = (char)next;
    if (second == '=' && strchr("+-*/%=!<>^&|", first) != NULL) {
        return 1;
    }
    if (first == '+' && second == '+') {
        return 1;
    }
    if (first == '-' && (second == '-' || second == '>')) {
        return 1;
    }
    if (first == '&' && second == '&') {
        return 1;
    }
    if (first == '|' && second == '|') {
        return 1;
    }
    if ((first == '<' && second == '<') || (first == '>' && second == '>')) {
        return 1;
    }
    return 0;
}

/* Handles '#' preprocessor lines (#include -> HEADER_FILE, #define/others -> MACRO) */
tok_type handle_preprocessor(FILE *fp, char lexem[], int *err_line) {
    int i = 0;
    char directive[32];
    int d_idx = 0;
    int c;

    *err_line = line;
    lexem[i++] = '#';
    lexem[i] = '\0';

    /* Skip spaces/tabs between '#' and directive name */
    c = get_char(fp);
    while (c == ' ' || c == '\t') {
        c = get_char(fp);
    }

    /* Read directive word (e.g., include, define) */
    while (c != EOF && (isalpha(c) || c == '_') && d_idx < (int)sizeof(directive) - 1) {
        directive[d_idx++] = (char)c;
        if (i < MAX_LEXEM - 1) {
            lexem[i++] = (char)c;
        }
        c = get_char(fp);
    }
    directive[d_idx] = '\0';
    lexem[i] = '\0';

    if (strcmp(directive, "include") == 0) {
        while (c == ' ' || c == '\t') {
            c = get_char(fp);
        }

        if (c == '<' || c == '"') {
            char end_delim = (c == '<') ? '>' : '"';
            int h_idx = 0;
            char header[MAX_LEXEM];

            header[h_idx++] = (char)c;
            c = get_char(fp);

            while (c != EOF && c != '\n' && c != end_delim && h_idx < MAX_LEXEM - 2) {
                header[h_idx++] = (char)c;
                c = get_char(fp);
            }

            if (c != end_delim) {
                snprintf(lexem, MAX_LEXEM, "#include %s", header);
                lexem[MAX_LEXEM - 1] = '\0';
                put_back(fp, c);
                return ERRORS;
            }

            header[h_idx++] = (char)end_delim;
            header[h_idx] = '\0';

            /* Consume trailing characters up to newline */
            while (c != EOF && c != '\n') {
                c = get_char(fp);
            }
            put_back(fp, c);

            snprintf(lexem, MAX_LEXEM, "%s", header);
            lexem[MAX_LEXEM - 1] = '\0';
            return HEADER_FILE;
        }

        put_back(fp, c);
        return ERRORS;
    }

    /* For #define and other preprocessor directives, read until end of line (honoring '\') */
    while (c != EOF) {
        if (c == '\\') {
            int next = get_char(fp);
            if (i < MAX_LEXEM - 2) {
                lexem[i++] = '\\';
            }
            if (next == '\n') {
                if (i < MAX_LEXEM - 2) {
                    lexem[i++] = '\n';
                }
                c = get_char(fp);
                continue;
            }
            c = next;
        }
        if (c == '\n') {
            put_back(fp, c);
            break;
        }
        if (i < MAX_LEXEM - 1) {
            lexem[i++] = (char)c;
        }
        c = get_char(fp);
    }

    lexem[i] = '\0';
    return MACRO;
}

/* Handles '//' line comments and '/ * ... * /' block comments */
tok_type handle_comment(FILE *fp, char lexem[], int first_slash_line) {
    int i = 0;
    int c = get_char(fp);

    if (c == '/') {
        lexem[i++] = '/';
        lexem[i++] = '/';
        c = get_char(fp);
        while (c != EOF && c != '\n') {
            if (i < MAX_LEXEM - 1) {
                lexem[i++] = (char)c;
            }
            c = get_char(fp);
        }
        put_back(fp, c);
        lexem[i] = '\0';
        return COMMENTS;
    }

    if (c == '*') {
        int prev = 0;
        lexem[i++] = '/';
        lexem[i++] = '*';
        c = get_char(fp);

        while (c != EOF) {
            if (i < MAX_LEXEM - 1) {
                lexem[i++] = (char)c;
            }
            if (prev == '*' && c == '/') {
                lexem[i] = '\0';
                return COMMENTS;
            }
            prev = c;
            c = get_char(fp);
        }

        lexem[i] = '\0';
        record_error(first_slash_line, "unclosed block comment");
        return ERRORS;
    }

    /* Not a comment; put back second character and treat '/' as an operator */
    put_back(fp, c);
    lexem[0] = '/';
    lexem[1] = '\0';
    return OPERATORS;
}

/* Handles string ("...") and character ('...') literals */
tok_type handle_literal(FILE *fp, char lexem[], char quote_char, int start_line) {
    int i = 0;
    int c;
    char msg[128];

    lexem[i++] = quote_char;
    c = get_char(fp);

    while (c != EOF) {
        if (i < MAX_LEXEM - 1) {
            lexem[i++] = (char)c;
        }
        if (c == '\\') {
            int esc = get_char(fp);
            if (esc == EOF) {
                break;
            }
            if (i < MAX_LEXEM - 1) {
                lexem[i++] = (char)esc;
            }
            c = get_char(fp);
            continue;
        }
        if (c == quote_char) {
            lexem[i] = '\0';
            return CONSTANTS;
        }
        if (c == '\n') {
            break;
        }
        c = get_char(fp);
    }

    lexem[i] = '\0';
    snprintf(msg, sizeof(msg), "unterminated %c literal", quote_char);
    record_error(start_line, msg);
    return ERRORS;
}

/* Reads the next token into lexem[] and returns its tok_type */
tok_type get_next_lexem(FILE *fp, char lexem[]) {
    int i = 0;
    int c = get_char(fp);

    /* 1. Skip whitespace */
    while (c != EOF && isspace(c)) {
        c = get_char(fp);
    }

    if (c == EOF) {
        lexem[0] = '\0';
        return END_OFFILE;
    }

    /* 2. Preprocessor directives (#include, #define, etc.) */
    if (c == '#') {
        int err_line = line;
        tok_type t = handle_preprocessor(fp, lexem, &err_line);
        if (t == ERRORS) {
            char msg[MAX_LEXEM + 64];
            snprintf(msg, sizeof(msg), "invalid preprocessor directive '%s'", lexem);
            record_error(err_line, msg);
        }
        return t;
    }

    /* 3. Comments or '/' operator */
    if (c == '/') {
        int start_line = line;
        tok_type t = handle_comment(fp, lexem, start_line);
        if (t != OPERATORS) {
            return t;
        }
        /* Fall through to operator check with '/' */
        c = '/';
    }

    /* 4. String and character literals */
    if (c == '"' || c == '\'') {
        return handle_literal(fp, lexem, (char)c, line);
    }

    /* 5. Identifiers and keywords */
    if (isalpha(c) || c == '_') {
        while (c != EOF && (isalnum(c) || c == '_') && i < MAX_LEXEM - 1) {
            lexem[i++] = (char)c;
            c = get_char(fp);
        }
        lexem[i] = '\0';
        put_back(fp, c);

        if (check_keyword(lexem)) {
            return KEYWORDS;
        }
        return IDENTIFIERS;
    }

    /* 6. Numeric constants (integers, floats, or invalid identifiers starting with digits) */
    if (isdigit(c)) {
        int seen_dot = 0;
        int invalid = 0;

        while (c != EOF && (isalnum(c) || c == '_' || c == '.') && i < MAX_LEXEM - 1) {
            if (c == '.') {
                if (seen_dot) {
                    invalid = 1;
                }
                seen_dot = 1;
            } else if (!isdigit(c)) {
                invalid = 1;
            }
            lexem[i++] = (char)c;
            c = get_char(fp);
        }
        lexem[i] = '\0';
        put_back(fp, c);

        if (invalid || lexem[i - 1] == '.') {
            return ERRORS;
        }
        return CONSTANTS;
    }

    /* 7. Special characters */
    if (strchr("(){}[];,", c) != NULL) {
        lexem[0] = (char)c;
        lexem[1] = '\0';
        check_open((char)c);
        return SPECIAL_CHAR;
    }

    /* 8. Operators (single-character or two-character) */
    if (strchr("+-*/%=<>!&|^~", c) != NULL) {
        int next = get_char(fp);
        lexem[0] = (char)c;
        if (is_two_char_op((char)c, next)) {
            lexem[1] = (char)next;
            lexem[2] = '\0';
        } else {
            lexem[1] = '\0';
            put_back(fp, next);
        }
        return OPERATORS;
    }

    /* 9. Any other single character is an error token */
    lexem[0] = (char)c;
    lexem[1] = '\0';
    return ERRORS;
}

void lexical_analyzer(FILE *fp) {
    char lexem[MAX_LEXEM];
    tok_type t;
    char msg[MAX_LEXEM + 64];

    line = 1;
    err_count = 0;
    memset(bracket_count, 0, sizeof(bracket_count));
    memset(last_open, 0, sizeof(last_open));

    while ((t = get_next_lexem(fp, lexem)) != END_OFFILE) {
        printf("%s : %s\n", lexem, type[t]);
        if (t == ERRORS) {
            if (isdigit((unsigned char)lexem[0])) {
                snprintf(msg, sizeof(msg), "'%s' is invalid constant or identifier", lexem);
                record_error(line, msg);
            } else if (lexem[0] != '#' && lexem[0] != '"' && lexem[0] != '\'') {
                snprintf(msg, sizeof(msg), "'%s' invalid character", lexem);
                record_error(line, msg);
            }
        }
    }

    check_unclosed();
    print_error_table();
    printf("Tokens generated.\n");
}