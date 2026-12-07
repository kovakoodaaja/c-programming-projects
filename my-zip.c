/* my-zip.c - compress files with run-length encoding (RLE) */

#include <stdio.h>
#include <stdlib.h>

/* Writes one run to stdout in binary format */
void write_run(int count, char character)
{
    /* The int is written as raw bytes (4 bytes). */
    fwrite(&count, sizeof(int), 1, stdout);
    fwrite(&character, sizeof(char), 1, stdout);
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        printf("my-zip: file1 [file2 ...]\n");
        exit(1);
    }

    int current = EOF;   /* character in the current run (EOF = no run yet) */
    int count = 0;       /* how many times it has been seen in a row */

    for (int i = 1; i < argc; i++) {
        FILE *fp = fopen(argv[i], "r");
        if (fp == NULL) {
            printf("my-zip: cannot open file\n");
            exit(1);
        }

        int c;
        while ((c = fgetc(fp)) != EOF) {
            if (c == current) {
                count++;
            } else {
                if (count > 0) {
                    write_run(count, (char) current);
                }
                current = c;
                count = 1;
            }
        }

        fclose(fp);
    }

    /* The last run has not been written yet. */
    if (count > 0) {
        write_run(count, (char) current);
    }

    return 0;
}