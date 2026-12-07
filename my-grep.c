/* my-grep.c - print the lines that contain a search term */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Print every line of 'fp' that contains 'term'. */
void grep_file(const char *term, FILE *fp)
{
    char *line = NULL;
    size_t size = 0;

    /* getline() grows the buffer as needed so lines can be any length. */
    while (getline(&line, &size, fp) != -1) {
        /* strstr() returns NULL if term is not found in the line. */
        if (strstr(line, term) != NULL) {
            printf("%s", line);
        }
    }

    free(line);
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        printf("my-grep: searchterm [file ...]\n");
        exit(1);
    }

    char *term = argv[1];

    /* Only a search term read from standard input. */
    if (argc == 2) {
        grep_file(term, stdin);
        return 0;
    }

    /* Otherwise search every file in order. */
    for (int i = 2; i < argc; i++) {
        FILE *fp = fopen(argv[i], "r");
        if (fp == NULL) {
            printf("my-grep: cannot open file\n");
            exit(1);
        }

        grep_file(term, fp);
        fclose(fp);
    }

    return 0;
}