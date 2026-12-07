/* my-cat.c - print the contents of one or more files */

#include <stdio.h>
#include <stdlib.h>

#define BUFFER_SIZE 1024

int main(int argc, char *argv[])
{
    char buffer[BUFFER_SIZE];

    /* argv[0] is the program name so the files start at argv[1] */
    for (int i = 1; i < argc; i++) {
        FILE *fp = fopen(argv[i], "r");
        if (fp == NULL) {
            printf("my-cat: cannot open file\n");
            exit(1);
        }

        /*
         * fgets() reads at most BUFFER_SIZE - 1 characters at a time.
         * A longer line is read in several pieces and each piece
         * is printed as it is so long lines are still correct
         */
        while (fgets(buffer, BUFFER_SIZE, fp) != NULL) {
            printf("%s", buffer);
        }

        fclose(fp);
    }

    return 0;
}