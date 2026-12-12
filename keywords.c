#include <string.h>
#include "keywords.h"

const char *keywords[] = {
    "auto", "break", "char", "const", "continue", "case", "default", "do",
    "double", "else", "enum", "extern", "float", "for", "goto", "if",
    "int", "long", "register", "return", "short", "signed", "sizeof", "static",
    "struct", "switch", "typedef", "union", "unsigned", "void", "volatile", "while"
};

/* returns 1 if word is a keyword, 0 if not */
int check_keyword(const char *word) {
    int count = sizeof(keywords) / sizeof(keywords[0]);
    for (int i = 0; i < count; i++) {
        if (strcmp(word, keywords[i]) == 0) {
            return 1;
        }
    }
    return 0;
}