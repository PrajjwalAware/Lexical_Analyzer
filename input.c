#include <stdio.h>
#include "lexical.h"

int main(void) {
    FILE *fp;
    char filename[30];

    printf("Enter the File Name :");
    scanf("%29s", filename);

    fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("File Not Opened\n");
        return 1;
    }

    printf("File Accessed\n");
    lexical_analyzer(fp);

    fclose(fp);
    return 0;
}