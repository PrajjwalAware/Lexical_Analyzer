#ifndef LEXICAL_H
#define LEXICAL_H

#include <stdio.h>

typedef enum {
    KEYWORDS,
    IDENTIFIERS,
    CONSTANTS,
    OPERATORS,
    SPECIAL_CHAR,
    COMMENTS,
    HEADER_FILE,
    MACRO,
    ERRORS,
    END_OFFILE,
    TYPE_COUNT
} tok_type;
#define RED        "\033[1;31m"
#define BLUE       "\033[1;34m"
#define RESET      "\033[0m"

#define MAX_ERRORS 256

typedef struct {
    int line;
    char error[256];
} ErrEntry;

void record_error(int line_num, const char *msg);
void print_error_table(void);
void lexical_analyzer(FILE *fp);

#endif